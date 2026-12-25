#!/usr/bin/env python3
"""Serveur MCP (stdio) de cgmesh : conversion et inventaire de modeles 3D.

Toute la logique est dans cgmesh-cli ; ce serveur valide les arguments, appelle
l'executable et borne ce qu'il rend. Bibliotheque standard seule : JSON-RPC 2.0,
un message par ligne sur stdin / stdout, comme le transport stdio de MCP.

Executable : variable d'environnement CGMESH_CLI, sinon celui de
build/<arbre>/cgmesh-cli/[<config>/] du depot, Release d'abord, puis le plus recent.
Delai maximal d'un appel : CGMESH_MCP_TIMEOUT, en secondes (300 par defaut).

Le fil principal lit stdin et repond aussitot, sauf aux appels d'outils, qu'un second
fil execute un par un. Le processus lance est arrete au delai depasse, sur
notifications/cancelled, a la fermeture de stdin et a la mort du serveur.
"""

from __future__ import annotations

import ctypes
import json
import math
import os
import queue
import re
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path

SERVER_NAME = "cgmesh"
SERVER_VERSION = "0.1.0"
PROTOCOL_VERSIONS = ("2025-06-18", "2025-03-26", "2024-11-05")  # la premiere par defaut
DEFAULT_TIMEOUT = 300.0
MAX_STDOUT = 64 << 20     # octets lus de cgmesh-cli
MAX_TEXT = 60_000         # caracteres rendus a l'assistant
MAX_STRING = 1000
LIST_LIMITS = (50, 10, 0)  # elements gardes par liste : la premiere limite qui tient dans MAX_TEXT

REPO = Path(__file__).resolve().parents[2]
EXE = "cgmesh-cli.exe" if os.name == "nt" else "cgmesh-cli"
CONFIGS = ("Release", "RelWithDebInfo", "Debug", ".")

HOW_TO_BUILD = (
    "Le compiler depuis la racine du depot : "
    "cmake -S . -B build/cgmesh-cli -DENABLE_CGMESH_CLI=ON -DENABLE_SINAIA=OFF <EXTERN_*> puis "
    "cmake --build build/cgmesh-cli --config Release --target cgmesh-cli ; "
    "ou designer l'executable par la variable d'environnement CGMESH_CLI. "
    "Details : cgmesh-cli/README.md.")


class ToolError(Exception):
    """Refus rendu a l'assistant comme resultat d'outil (isError)."""


class Stopped(Exception):
    """L'appel est annule, ou le serveur s'arrete : il n'a pas de reponse."""


class RpcError(Exception):
    def __init__(self, code: int, message: str):
        super().__init__(message)
        self.code = code


# -------------------------------------------------------------- cgmesh-cli

def cli_path() -> Path:
    env = os.environ.get("CGMESH_CLI")
    if env:
        if not os.path.isfile(env):
            raise ToolError(f"CGMESH_CLI ne designe pas un fichier : {env}. {HOW_TO_BUILD}")
        return Path(env)
    for config in CONFIGS:
        found = [p for p in (REPO / "build").glob(f"*/cgmesh-cli/{config}/{EXE}") if p.is_file()]
        if found:
            return max(found, key=lambda p: p.stat().st_mtime)
    raise ToolError(f"cgmesh-cli introuvable sous {REPO / 'build'}. {HOW_TO_BUILD}")


def call_timeout() -> float:
    try:
        value = float(os.environ.get("CGMESH_MCP_TIMEOUT", ""))
    except ValueError:
        return DEFAULT_TIMEOUT
    return value if math.isfinite(value) and value > 0 else DEFAULT_TIMEOUT


def make_kill_job():
    """Windows : objet Job qui tue ses processus quand sa derniere poignee se ferme, donc a
    la mort du serveur, meme brutale. None si le systeme le refuse."""
    from ctypes import wintypes

    class BasicLimits(ctypes.Structure):
        _fields_ = [("PerProcessUserTimeLimit", ctypes.c_int64), ("PerJobUserTimeLimit", ctypes.c_int64),
                    ("LimitFlags", wintypes.DWORD), ("MinimumWorkingSetSize", ctypes.c_size_t),
                    ("MaximumWorkingSetSize", ctypes.c_size_t), ("ActiveProcessLimit", wintypes.DWORD),
                    ("Affinity", ctypes.c_size_t), ("PriorityClass", wintypes.DWORD), ("SchedulingClass", wintypes.DWORD)]

    class ExtendedLimits(ctypes.Structure):
        _fields_ = [("BasicLimitInformation", BasicLimits), ("IoInfo", ctypes.c_uint64 * 6),
                    ("ProcessMemoryLimit", ctypes.c_size_t), ("JobMemoryLimit", ctypes.c_size_t),
                    ("PeakProcessMemoryUsed", ctypes.c_size_t), ("PeakJobMemoryUsed", ctypes.c_size_t)]

    KILL_ON_JOB_CLOSE, EXTENDED_LIMIT_INFORMATION = 0x2000, 9
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.CreateJobObjectW.restype = wintypes.HANDLE
    kernel.CreateJobObjectW.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR]
    kernel.SetInformationJobObject.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD]
    kernel.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
    job = kernel.CreateJobObjectW(None, None)
    limits = ExtendedLimits()
    limits.BasicLimitInformation.LimitFlags = KILL_ON_JOB_CLOSE
    if not job or not kernel.SetInformationJobObject(job, EXTENDED_LIMIT_INFORMATION, ctypes.byref(limits),
                                                     ctypes.sizeof(limits)):
        return None
    return lambda proc: kernel.AssignProcessToJobObject(job, int(proc._handle))


def popen_options() -> dict:
    if os.name == "nt":
        return {"creationflags": subprocess.CREATE_NO_WINDOW}
    if sys.platform.startswith("linux"):
        PR_SET_PDEATHSIG = 1
        prctl = ctypes.CDLL(None).prctl
        return {"preexec_fn": lambda: prctl(PR_SET_PDEATHSIG, signal.SIGKILL)}
    return {}


ADOPT = make_kill_job() if os.name == "nt" else None


class Call:
    """Un appel d'outil : son processus, et la demande de l'arreter venue d'un autre fil."""

    def __init__(self):
        self._lock = threading.Lock()
        self._proc = None
        self._stopped = False

    def start(self, command: list[str]):
        with self._lock:
            if self._stopped:
                raise Stopped
            # stdin ferme : celui du serveur porte la session JSON-RPC.
            self._proc = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                          stderr=subprocess.DEVNULL, **popen_options())
            if ADOPT:
                ADOPT(self._proc)
            return self._proc

    def stop(self) -> None:
        with self._lock:
            self._stopped = True
            if self._proc is not None:
                self._proc.kill()

    @property
    def stopped(self) -> bool:
        return self._stopped


def part_files(output: str | None) -> set[str]:
    """Fichiers temporaires que cgmesh pose a cote d'une sortie (part_file.h), .mtl d'un OBJ compris."""
    if output is None:
        return set()
    directory, name = os.path.split(output)
    names = [name] + ([name[:-3] + "mtl"] if name.lower().endswith(".obj") else [])
    pattern = re.compile("(?:" + "|".join(map(re.escape, names)) + r")\.\d+\.part")
    try:
        return {os.path.join(directory, n) for n in os.listdir(directory) if pattern.fullmatch(n)}
    except OSError:
        return set()


def run_cli(call: Call, *args: str, output: str | None = None) -> dict:
    """Lance cgmesh-cli sans shell et rend son objet JSON. Un processus arrete avant sa fin
    laisse ses fichiers temporaires : ceux de `output` apparus pendant l'appel sont supprimes."""
    exe, timeout = cli_path(), call_timeout()
    deadline = time.monotonic() + timeout
    before = part_files(output)
    try:
        proc = call.start([str(exe), *args])
    except OSError as e:
        raise ToolError(f"lancement impossible de {exe} : {e}") from e

    chunks: list[bytes] = []
    reader = threading.Thread(target=lambda: chunks.append(proc.stdout.read(MAX_STDOUT + 1)), daemon=True)
    reader.start()
    killed = False
    try:
        reader.join(timeout)
        out = chunks[0] if chunks else None
        if out is not None and len(out) > MAX_STDOUT:
            raise ToolError(f"cgmesh-cli : sortie de plus de {MAX_STDOUT >> 20} Mio, processus arrete")
        try:
            if out is None:
                raise subprocess.TimeoutExpired(args, timeout)
            code = proc.wait(max(0.0, deadline - time.monotonic()) + 1.0)
        except subprocess.TimeoutExpired:
            raise ToolError(f"cgmesh-cli : delai de {timeout:g} s depasse, processus arrete "
                            "(CGMESH_MCP_TIMEOUT le change)") from None
    finally:
        if proc.poll() is None:
            killed = True
            proc.kill()
            proc.wait()
        reader.join()
        proc.stdout.close()
        if killed or call.stopped:
            for path in part_files(output) - before:
                try:
                    os.remove(path)
                except OSError:
                    pass
    if call.stopped:
        raise Stopped

    try:
        doc = json.loads(out)
    except (ValueError, RecursionError):
        doc = None
    if not isinstance(doc, dict):
        raise ToolError(f"cgmesh-cli s'est arrete sans rendre de JSON (code {code:#x}) : {exe}")
    return doc


# ------------------------------------------------------------------ outils

def tool_convert(call: Call, args: dict) -> dict:
    options = []
    if "scale" in args:
        options += ["--scale", repr(float(args["scale"]))]
    if args.get("overwrite", False):
        options.append("--overwrite")
    output = os.path.abspath(args["output"])
    return run_cli(call, "convert", *options, "--", os.path.abspath(args["input"]), output, output=output)


def tool_info(call: Call, args: dict) -> dict:
    return run_cli(call, "info", "--", os.path.abspath(args["input"]))


def tool_formats(call: Call, _args: dict) -> dict:
    return {**run_cli(call, "formats"), "executable": str(cli_path())}


# openWorldHint : un modele nomme d'autres fichiers, que l'importeur lit, hors de son
# repertoire et sur un partage reseau compris (FBX, 3DM, 3DS, glTF).
INPUT_PROP = {"type": "string", "minLength": 1,
              "description": "Chemin du modele a lire, absolu de preference ; relatif : au repertoire du "
                             "serveur, la racine du depot. L'outil formats donne les extensions lues."}

TOOLS = {
    "convert": {
        "fn": tool_convert,
        "description": "Convertit un modele 3D (3ds Max, OBJ, glTF, FBX, STEP, 3DS, 3DM, STL...) en .glb, .obj "
                       "ou .stl, selon l'extension de la sortie. Rend les fichiers ecrits, les compteurs, les "
                       "dimensions (mm ; pour un GLB, aussi celles ecrites en metres), `losses` (ce que le "
                       "format de sortie ne porte pas) et `warnings` (messages de lecture : texture "
                       "introuvable, objet ignore...). Une sortie existante est refusee sauf overwrite=true ; "
                       "un OBJ ecrit aussi un .mtl. Le GLB embarque les textures.",
        "annotations": {"readOnlyHint": False, "destructiveHint": True, "idempotentHint": True, "openWorldHint": True},
        "inputSchema": {
            "type": "object", "required": ["input", "output"], "additionalProperties": False,
            "properties": {
                "input": INPUT_PROP,
                "output": {"type": "string", "minLength": 1,
                           "description": "Chemin du fichier a ecrire, en .glb, .obj ou .stl ; son repertoire "
                                          "doit exister. Jamais le fichier d'entree."},
                "scale": {"type": "number", "exclusiveMinimum": 0,
                          "description": "Facteur d'echelle du GLB (1 par defaut), pour un modele qui n'est pas en "
                                         "millimetres : 25.4 pour des pouces. Refuse pour .obj et .stl s'il "
                                         "differe de 1."},
                "overwrite": {"type": "boolean",
                              "description": "Remplacer la sortie si elle existe (.mtl d'un OBJ compris). Faux "
                                             "par defaut ; a ne mettre que si l'utilisateur l'accepte."},
            }},
    },
    "info": {
        "fn": tool_info,
        "description": "Inventaire d'un modele 3D sans rien ecrire : maillages, sommets, faces, triangles, "
                       "dimensions (mm par convention de cgmesh, le fichier ne dit pas toujours son unite), "
                       "materiaux, textures (nom, taille, provenance : embedded, file, generated, loaded ou "
                       "missing), relief, messages de lecture. Une liste trop longue est coupee, avec le "
                       "nombre d'elements omis sous `<liste>_omitted`.",
        "annotations": {"readOnlyHint": True, "openWorldHint": True},
        "inputSchema": {"type": "object", "required": ["input"], "additionalProperties": False,
                        "properties": {"input": INPUT_PROP}},
    },
    "formats": {
        "fn": tool_formats,
        "description": "Formats lus et ecrits par cette construction de cgmesh-cli, avec leurs extensions, et "
                       "chemin de l'executable employe.",
        "annotations": {"readOnlyHint": True, "openWorldHint": False},
        "inputSchema": {"type": "object", "additionalProperties": False, "properties": {}},
    },
}


def check_arguments(args: dict, schema: dict) -> None:
    """Applique la partie de JSON Schema que les schemas de TOOLS emploient."""
    props = schema["properties"]
    for name in schema.get("required", []):
        if name not in args:
            raise ToolError(f"argument manquant : {name}")
    for name, value in args.items():
        prop = props.get(name)
        if prop is None:
            raise ToolError(f"argument inconnu : {name[:100]!r} ; admis : {', '.join(props) or 'aucun'}")
        kind = prop["type"]
        if kind == "string":
            if not isinstance(value, str) or not value or "\0" in value:
                raise ToolError(f"{name} : chaine non vide attendue")
        elif kind == "boolean":
            if not isinstance(value, bool):
                raise ToolError(f"{name} : booleen attendu")
        elif kind == "number":
            try:
                valid = not isinstance(value, bool) and isinstance(value, (int, float)) and \
                    math.isfinite(value) and value > prop["exclusiveMinimum"]
            except OverflowError:
                valid = False
            if not valid:
                raise ToolError(f"{name} : nombre fini superieur a {prop['exclusiveMinimum']} attendu")


# ---------------------------------------------------------- sortie bornee

def trimmed(node, limit: int):
    if isinstance(node, str):
        return node if len(node) <= MAX_STRING else node[:MAX_STRING] + "..."
    if isinstance(node, list):
        return [trimmed(v, limit) for v in node[:limit]]
    if isinstance(node, dict):
        out = {}
        for key, value in node.items():
            out[key] = trimmed(value, limit)
            if isinstance(value, list) and len(value) > limit:
                out[key + "_omitted"] = len(value) - limit
        return out
    return node


def bounded_text(doc: dict) -> str:
    text = ""
    for limit in LIST_LIMITS:
        text = json.dumps(trimmed(doc, limit), ensure_ascii=False, indent=1)
        if len(text) <= MAX_TEXT:
            return text
    return text[:MAX_TEXT] + "..."


def tool_result(text: str, is_error: bool) -> dict:
    return {"content": [{"type": "text", "text": text}], "isError": is_error}


# ---------------------------------------------------------------- JSON-RPC

def dispatch(call: Call, method: str, params: dict) -> dict:
    if method == "initialize":
        asked = params.get("protocolVersion")
        return {"protocolVersion": asked if asked in PROTOCOL_VERSIONS else PROTOCOL_VERSIONS[0],
                "capabilities": {"tools": {}},
                "serverInfo": {"name": SERVER_NAME, "version": SERVER_VERSION}}
    if method == "ping":
        return {}
    if method == "tools/list":
        return {"tools": [{"name": name, **{k: v for k, v in tool.items() if k != "fn"}}
                          for name, tool in TOOLS.items()]}
    if method == "tools/call":
        name = params.get("name")
        tool = TOOLS.get(name) if isinstance(name, str) else None
        if tool is None:
            raise RpcError(-32602, f"outil inconnu : {str(name)[:100]!r}")
        args = params.get("arguments")
        if args is None:
            args = {}
        if not isinstance(args, dict):
            raise RpcError(-32602, "arguments : objet attendu")
        try:
            check_arguments(args, tool["inputSchema"])
            doc = tool["fn"](call, args)
        except ToolError as e:
            return tool_result(str(e), True)
        return tool_result(bounded_text(doc), doc.get("ok") is not True)
    raise RpcError(-32601, f"methode inconnue : {method[:100]!r}")


def error_reply(msg_id, code: int, message: str) -> dict:
    return {"jsonrpc": "2.0", "id": msg_id, "error": {"code": code, "message": message}}


def handle(call: Call, msg) -> dict | None:
    """Reponse a un message, None s'il n'en appelle pas (notification, reponse du client)."""
    if not isinstance(msg, dict):
        return error_reply(None, -32600, "requete invalide : objet attendu")
    if "method" not in msg and ("result" in msg or "error" in msg):
        return None
    msg_id = msg.get("id")
    id_ok = msg_id is None or (isinstance(msg_id, (str, int)) and not isinstance(msg_id, bool)) or (isinstance(msg_id, float) and math.isfinite(msg_id))
    if msg.get("jsonrpc") != "2.0" or not isinstance(msg.get("method"), str) or not id_ok:
        return error_reply(msg_id if id_ok else None, -32600, "requete invalide")
    if "id" not in msg:
        return None
    params = msg.get("params")
    if params is None:
        params = {}
    try:
        if not isinstance(params, dict):
            raise RpcError(-32602, "params : objet attendu")
        return {"jsonrpc": "2.0", "id": msg_id, "result": dispatch(call, msg["method"], params)}
    except Stopped:
        return None
    except RpcError as e:
        return error_reply(msg_id, e.code, str(e))
    except Exception as e:  # une panne d'outil n'arrete pas le serveur
        return error_reply(msg_id, -32603, f"erreur interne : {type(e).__name__} : {e}"[:MAX_STRING])


def not_json(constant: str):
    raise ValueError(f"{constant} n'est pas du JSON")


def id_key(msg_id) -> str:
    return json.dumps(msg_id, sort_keys=True)


def is_tool_call(msg) -> bool:
    return isinstance(msg, dict) and msg.get("method") == "tools/call" and "id" in msg


class Server:
    def __init__(self):
        self._jobs: queue.Queue = queue.Queue()
        self._calls: list[tuple[str, Call]] = []   # appels en attente ou en cours
        self._lock = threading.Lock()       # _calls
        self._output = threading.Lock()
        self._worker = threading.Thread(target=self._work, daemon=True)
        self._worker.start()

    def receive(self, line: bytes) -> None:
        try:
            msg = json.loads(line, parse_constant=not_json)
        except (ValueError, RecursionError):
            return self._send(error_reply(None, -32700, "JSON illisible"))
        if msg == []:
            return self._send(error_reply(None, -32600, "requete invalide : lot vide"))
        messages = msg if isinstance(msg, list) else [msg]
        for m in messages:
            if isinstance(m, dict) and m.get("method") == "notifications/cancelled" and isinstance(m.get("params"), dict):
                self._cancel(m["params"].get("requestId"))
        calls = [Call() if is_tool_call(m) else None for m in messages]
        with self._lock:
            self._calls += [(id_key(m["id"]), call) for m, call in zip(messages, calls) if call]
        job = (messages, calls, isinstance(msg, list))
        if any(calls):
            self._jobs.put(job)
        else:
            self._run(*job)

    def close(self) -> None:
        """Arrete l'appel en cours et abandonne les suivants."""
        with self._lock:
            calls = list(self._calls)
        for _, call in calls:
            call.stop()
        self._jobs.put(None)
        self._worker.join(10)

    def _cancel(self, msg_id) -> None:
        with self._lock:
            calls = [call for key, call in self._calls if key == id_key(msg_id)]
        for call in calls:
            call.stop()

    def _work(self) -> None:
        while (job := self._jobs.get()) is not None:
            self._run(*job)

    def _run(self, messages: list, calls: list, is_batch: bool) -> None:
        replies = []
        for m, call in zip(messages, calls):
            reply = handle(call or Call(), m)
            if call:
                with self._lock:
                    self._calls = [entry for entry in self._calls if entry[1] is not call]
                if call.stopped:
                    continue
            if reply is not None:
                replies.append(reply)
        if replies:
            self._send(replies if is_batch else replies[0])

    def _send(self, reply) -> None:
        # ASCII : une chaine JSON peut porter un demi-substitut, qu'UTF-8 ne sait pas ecrire.
        with self._output:
            try:
                sys.stdout.buffer.write(json.dumps(reply).encode("ascii") + b"\n")
                sys.stdout.buffer.flush()
            except OSError:
                pass   # client parti : la fermeture de stdin suit


def main() -> None:
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    server = Server()
    try:
        for line in sys.stdin.buffer:
            if line.strip():
                server.receive(line)
    finally:
        server.close()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
