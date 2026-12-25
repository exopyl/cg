#!/usr/bin/env python3
"""Controle de cgmesh-cli et de son serveur MCP, par processus reels.

Usage : python -I cgmesh-cli/tests/check_cgmesh_cli.py <chemin de cgmesh-cli> [--timeout s]

Les modeles sont ecrits par le script dans un repertoire temporaire, supprime a la
fin. Chaque appel de la CLI doit rendre un seul objet JSON sur stdout et rien sur
stderr. Le serveur est lance comme le fait un client MCP : une session stdio.

Une ligne VERT ou ROUGE par controle, puis le compte. Code de retour 0 si tout est
vert, 1 sinon, 2 si la ligne de commande est invalide. Bibliotheque standard seule.
"""

import argparse
import json
import os
import stat
import struct
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path

SERVER = Path(__file__).resolve().parents[1] / "mcp" / "cgmesh_mcp.py"

# Tetraedre de 10 x 20 x 30, un quadrilatere en plus dans un second objet.
OBJ = """mtllib {mtl}
v 0 0 0
v 10 0 0
v 0 20 0
v 0 0 30
vt 0 0
vt 1 0
vt 0 1
o tetra
usemtl rouge
f 1/1 3/3 2/2
f 1/1 2/2 4/3
f 2/1 3/2 4/3
f 3/1 1/2 4/3
v 10 20 0
o carre
usemtl rouge
f 1/1 2/2 5/3 3/1
"""
MTL = "newmtl rouge\nKd 1 0 0\n"


class Checks:
    def __init__(self, exe: str, directory: str, timeout: float):
        self.exe, self.dir, self.timeout = exe, directory, timeout
        self.results: list[bool] = []

    def run(self, *args: str):
        """(code, objet JSON, ou None si stdout n'en est pas exactement un ou si stderr n'est pas vide)."""
        p = subprocess.run([self.exe, *args], stdin=subprocess.DEVNULL, capture_output=True,
                           timeout=self.timeout, cwd=self.dir)
        try:
            doc = json.loads(p.stdout.decode("utf-8"))
        except ValueError:
            doc = None
        return p.returncode, doc if isinstance(doc, dict) and not p.stderr else None

    def path(self, name: str) -> str:
        return os.path.join(self.dir, name)

    def write(self, name: str, data) -> str:
        with open(self.path(name), "wb") as f:
            f.write(data if isinstance(data, bytes) else data.encode("utf-8"))
        return self.path(name)

    def read(self, name: str) -> bytes:
        with open(self.path(name), "rb") as f:
            return f.read()

    def check(self, name: str, ok: object, detail: object = "") -> None:
        self.results.append(bool(ok))
        print(("VERT " if ok else "ROUGE") + " " + name + ("" if ok else " : " + str(detail)[:600]))

    def refused(self, name: str, code: int, reason: str, *args: str, absent: str | None = None) -> None:
        """L'appel est refuse avec ce code et ce motif, et n'ecrit pas `absent`."""
        got, doc = self.run(*args)
        self.check(name, got == code and doc and doc.get("ok") is False and doc.get("reason") == reason
                   and doc.get("error") and not (absent and os.path.exists(self.path(absent))), (got, doc))


def glb_json(data: bytes) -> dict:
    size = struct.unpack("<I", data[12:16])[0]
    return json.loads(data[20:20 + size])


def near(a: dict, b: dict) -> bool:
    return a["unit"] == b["unit"] and all(abs(a[k] - b[k]) < 1e-4 for k in "xyz")


def has_part_files(c: Checks) -> bool:
    return any(n.endswith(".part") for n in os.listdir(c.dir))


# --------------------------------------------------------------------- CLI

def check_formats(c: Checks) -> None:
    code, doc = c.run("formats")
    read = {e for f in (doc or {}).get("read", []) for e in f["extensions"]}
    write = {f["extension"]: f["scale"] for f in (doc or {}).get("write", [])}
    c.check("formats", code == 0 and {"obj", "stl", "glb", "max", "fbx"} <= read and "scad" not in read
            and write == {"obj": False, "stl": False, "glb": True}, doc)


def check_convert(c: Checks) -> None:
    size = {"x": 10, "y": 20, "z": 30, "unit": "mm"}
    for name in ("simple", "modèle été", "寺院"):
        source = c.write(name + ".obj", OBJ.format(mtl="base.mtl"))
        for ext in ("glb", "obj", "stl"):
            out = c.path(f"sortie {name}.{ext}")
            code, doc = c.run("convert", source, out)
            ok = (code == 0 and doc and doc["ok"] and doc["output"] == out and doc["dimensions"] == size
                  and (doc["mesh_count"], doc["vertices"], doc["faces"], doc["triangles"]) == (2, 8, 5, 6))
            files = [out] + ([out[:-4] + ".mtl"] if ext == "obj" else [])
            ok = ok and [(f["path"], f["bytes"]) for f in doc["files"]] == [(f, os.path.getsize(f)) for f in files]
            back_code, back = c.run("info", out)
            c.check(f"convert puis info : {name}.{ext}", ok and back_code == 0 and near(back["dimensions"], size)
                    and back["triangles"] == 6, (code, doc, back))
    code, doc = c.run("convert", c.path("simple.obj"), c.path("pertes.stl"))
    c.check("pertes du STL", code == 0 and doc["losses"] and doc["losses"][0]["kind"] == "attribute_omitted", doc)


def check_scale(c: Checks) -> None:
    source = c.path("simple.obj")
    code, doc = c.run("convert", "--scale", "17.8", source, c.path("s.glb"))
    node_scales = [n["scale"][0] for n in glb_json(c.read("s.glb"))["nodes"] if "scale" in n] if code == 0 else []
    written = (doc or {}).get("written_dimensions", {})
    c.check("--scale 17.8 : noeud et dimensions ecrites", code == 0 and node_scales
            and all(abs(s - 0.0178) < 1e-9 for s in node_scales) and written["unit"] == "m"
            and abs(written["z"] - 0.534) < 1e-9 and doc["dimensions"]["z"] == 30, (node_scales, doc))
    for ext in ("obj", "stl"):
        c.refused(f"--scale 2 refuse en .{ext}", 1, "scale-unsupported",
                  "convert", "--scale", "2", source, c.path("s2." + ext), absent="s2." + ext)
    code, doc = c.run("convert", "--scale", "1", source, c.path("s1.stl"))
    c.check("--scale 1 admis en .stl", code == 0, doc)
    for bad in ("0", "-1", "nan", "inf", "1e999", "1,5", "2x", " 2", ""):
        c.refused(f"--scale {bad!r}", 2, "usage", "convert", "--scale", bad, source, c.path("bad.glb"), absent="bad.glb")


def check_refusals(c: Checks) -> None:
    source = c.path("simple.obj")
    c.write("la.glb", "ancien")
    c.refused("sortie existante", 1, "output-exists", "convert", source, c.path("la.glb"))
    c.check("sortie existante intacte", c.read("la.glb") == b"ancien")
    code, doc = c.run("convert", "--overwrite", source, c.path("la.glb"))
    c.check("--overwrite remplace", code == 0 and c.read("la.glb")[:4] == b"glTF", doc)

    c.write("lib.mtl", "ancien")
    c.refused(".mtl existant", 1, "output-exists", "convert", source, c.path("lib.obj"), absent="lib.obj")
    c.check(".mtl existant intact", c.read("lib.mtl") == b"ancien")
    code, doc = c.run("convert", source, c.path("lib.obj"), "--overwrite")
    c.check("--overwrite remplace le .mtl", code == 0 and b"newmtl" in c.read("lib.mtl"), doc)

    before = c.read("la.glb")
    c.refused("sortie = entree", 1, "same-file", "convert", c.path("la.glb"), c.path("la.glb"))
    c.refused("sortie = entree, --overwrite", 1, "same-file", "convert", "--overwrite", c.path("la.glb"), c.path("la.glb"))
    c.refused("sortie = entree, autre ecriture du chemin", 1, "same-file",
              "convert", "--overwrite", c.path("la.glb"), os.path.join(c.dir, ".", "la.glb"))
    if os.name == "nt":
        c.refused("sortie = entree, autre casse", 1, "same-file",
                  "convert", "--overwrite", c.path("la.glb"), c.path("LA.GLB"))
    os.link(c.path("la.glb"), c.path("lien.glb"))
    c.refused("sortie = entree, lien dur", 1, "same-file", "convert", "--overwrite", c.path("la.glb"), c.path("lien.glb"))
    c.check("entree intacte", c.read("la.glb") == before)

    c.write("protege.glb", "ancien")
    os.chmod(c.path("protege.glb"), stat.S_IREAD)
    if os.name == "nt":
        c.refused("sortie en lecture seule", 1, "write", "convert", "--overwrite", source, c.path("protege.glb"))
        c.check("sortie en lecture seule intacte", c.read("protege.glb") == b"ancien" and not has_part_files(c))
    os.chmod(c.path("protege.glb"), stat.S_IREAD | stat.S_IWRITE)

    os.mkdir(c.path("rep.glb"))
    c.refused("sortie = repertoire", 1, "output-not-a-file", "convert", "--overwrite", source, c.path("rep.glb"))
    c.refused("repertoire de sortie absent", 1, "output-directory", "convert", source, c.path("absent/x.glb"))
    for name in ("x.xyz", "x", "x.scad"):
        c.refused(f"format de sortie : {name}", 1, "output-format", "convert", source, c.path(name), absent=name)


def check_command_line(c: Checks) -> None:
    source, out = c.path("simple.obj"), c.path("cl.glb")
    for name, args in {
        "aucune commande": [], "commande inconnue": ["convertir"], "option inconnue": ["convert", "--force", source, out],
        "option inconnue apres les fichiers": ["convert", source, out, "-f"],
        "option de convert donnee a info": ["info", "--overwrite", source],
        "option donnee deux fois": ["convert", "--scale", "2", "--scale", "3", source, out],
        "valeur absente": ["convert", source, out, "--scale"], "sortie absente": ["convert", source],
        "fichier en trop": ["info", source, source], "argument de formats": ["formats", "x"],
    }.items():
        c.refused(name, 2, "usage", *args, absent="cl.glb")

    c.write("-tiret.obj", OBJ.format(mtl="base.mtl"))
    c.refused("nom en - sans --", 2, "usage", "info", "-tiret.obj")
    code, doc = c.run("convert", "--", "-tiret.obj", "--overwrite.glb")
    c.check("noms en - apres --", code == 0 and os.path.exists(c.path("--overwrite.glb")), doc)


def check_inputs(c: Checks) -> None:
    glb = c.read("la.glb")
    c.write("tronque.glb", glb[:len(glb) // 2])
    c.write("vide.max", "")
    c.write("vide.obj", "# rien\n")
    c.write("bruit.max", bytes(range(256)) * 40)
    os.mkdir(c.path("dossier.obj"))
    for name, reason in (("absent.obj", "input-not-found"), ("dossier.obj", "input-not-a-file"),
                         ("base.mtl", "input-format"), ("tronque.glb", "read"), ("vide.max", "read"),
                         ("bruit.max", "read"), ("vide.obj", "empty")):
        c.refused(f"info {name}", 1, reason, "info", c.path(name))
        c.refused(f"convert {name}", 1, reason, "convert", c.path(name), c.path("non.glb"), absent="non.glb")


def check_messages(c: Checks) -> None:
    # Texture absente, nom de materiau en Windows-1252, lignes que le lecteur signale.
    c.write("bruyant.mtl", b"newmtl caf\xe9\nKd 1 1 1\nmap_Kd absente.png\nrefl reflet.png\n"
            + b"".join(b"inconnu%d \xe9\n" % i for i in range(3000)) + b"repete\n" * 3)
    source = c.write("bruyant.obj", OBJ.format(mtl="bruyant.mtl").replace("rouge", "caf\u00e9").encode("latin-1"))
    code, doc = c.run("info", source)
    c.check("messages captures, bornes, en UTF-8", code == 0 and doc and 100 < len(doc["warnings"]) <= 202
            and any("inconnu0 é" in w for w in doc["warnings"]) and any("omises" in w for w in doc["warnings"]), doc)
    c.check("texture introuvable", code == 0 and {"name": "absente.png", "origin": "missing"} in doc["textures"],
            doc and doc["textures"])
    c.check("nom de materiau Windows-1252", code == 0 and "café" in [m["name"] for m in doc["materials"]],
            doc and doc["materials"])
    code, doc = c.run("convert", source, c.path("bruyant.glb"))
    c.check("convert : messages et pertes", code == 0 and doc and doc["warnings"]
            and "texture_omitted" in [p["kind"] for p in doc["losses"]], doc)


def check_companions(c: Checks) -> None:
    c.write("couleur.ppm", b"P6\n1 1\n255\n\x0a\x14\x1e")
    c.write("lib2.mtl", "newmtl rouge\nmap_Kd couleur.ppm\n")
    c.write("nu.obj", OBJ.format(mtl="lib2.mtl"))
    # Le repertoire courant est celui du modele : nom nu.
    code, doc = c.run("info", "nu.obj")
    c.check("OBJ par son nom nu : texture trouvee", code == 0 and not doc["warnings"]
            and doc["textures"] == [{"name": "couleur.ppm", "origin": "file", "width": 1, "height": 1}], doc)
    c.write("orphelin.obj", OBJ.format(mtl="perdu.mtl"))
    code, doc = c.run("info", "orphelin.obj")
    c.check("mtllib introuvable signale", code == 0 and any("perdu.mtl" in w for w in doc["warnings"]), doc)

    code, doc = c.run("convert", "nu.obj", "nu.glb")
    os.rename(c.path("nu.glb"), c.path("NU2.GLB"))
    code, doc = c.run("info", "NU2.GLB")
    c.check(".GLB en majuscules", code == 0 and doc["textures"][0]["origin"] == "embedded", doc)

    before = c.read("lib2.mtl")
    for source in ("nu.obj", c.path("nu.obj")):
        c.refused("le .mtl de l'entree n'est pas remplace", 1, "input-companion",
                  "convert", "--overwrite", source, "lib2.obj", absent="lib2.obj")
    os.mkdir(c.path("sous"))
    c.write("sous/lib3.mtl", MTL)
    c.write("nu3.obj", " mtllib\tautre.mtl\r\n" + OBJ.format(mtl="sous/lib3.mtl"))
    c.refused("le .mtl de l'entree, dans un sous-repertoire", 1, "input-companion",
              "convert", "--overwrite", "nu3.obj", "sous/lib3.obj", absent="sous/lib3.obj")
    c.check(".mtl de l'entree intact", c.read("lib2.mtl") == before and c.read("sous/lib3.mtl") == MTL.encode())
    code, doc = c.run("convert", "nu.obj", "lib2.glb")
    c.check("un .glb du meme nom est admis", code == 0, doc)

    # Echec d'ecriture : les pertes deja connues accompagnent l'erreur.
    c.write("verrou.glb", "ancien")
    if os.name == "nt":
        os.chmod(c.path("verrou.glb"), stat.S_IREAD)
        code, doc = c.run("convert", "--overwrite", "bruyant.obj", "verrou.glb")
        os.chmod(c.path("verrou.glb"), stat.S_IREAD | stat.S_IWRITE)
        c.check("pertes jointes a l'erreur", code == 1 and doc["reason"] == "write" and doc.get("losses"), doc)

    # Le GLB omet le maillage au sommet non fini : le compte vient du fichier ecrit.
    c.write("trou.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\nv nan 0 0\no a\nf 1 2 3\no b\nf 1 2 4\n")
    for ext, count in (("glb", 1), ("stl", 2), ("obj", None)):
        code, doc = c.run("convert", "trou.obj", "trou2." + ext)
        c.check(f"triangles ecrits en .{ext}", code == 0 and doc["triangles"] == 2
                and doc.get("written_triangles") == count, doc)

    c.write("loin.obj", "v 0 0 0\nv 1e30 0 0\nv 0 1e30 0\nf 1 2 3\n")
    c.refused("coordonnees hors float a l'echelle", 1, "scale-range",
              "convert", "--scale", "1e13", "loin.obj", "loin.glb", absent="loin.glb")
    for bad in ("1e-40", "1e42"):
        c.refused(f"--scale {bad} hors float", 2, "usage", "convert", "--scale", bad, "nu.obj", "x.glb", absent="x.glb")


def check_paths(c: Checks) -> None:
    if os.name != "nt":
        return
    c.refused("flux NTFS en sortie", 1, "path", "convert", "nu.obj", "NU2.GLB:x.glb")
    c.refused("flux NTFS en entree", 1, "path", "info", c.path("nu.obj:x.obj"))
    long_name = "x" * 240
    c.refused("chemin long en sortie", 1, "path-too-long", "convert", "nu.obj", c.path(long_name + ".glb"))
    c.refused("chemin long en entree", 1, "path-too-long", "info", c.path(long_name + ".obj"))


# ------------------------------------------------------------- serveur MCP

class Session:
    """Un serveur lance comme par un client MCP ; `replies` se remplit au fil de l'eau."""

    def __init__(self, c: Checks, server: Path = SERVER, **env: str):
        self.replies: list = []
        self.timeout = c.timeout
        self.proc = subprocess.Popen([sys.executable, "-I", str(server)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE, cwd=c.dir, env={**os.environ, "CGMESH_CLI": c.exe, **env})
        self._reader = threading.Thread(target=self._read, daemon=True)
        self._reader.start()

    def _read(self) -> None:
        for line in self.proc.stdout:
            self.replies.append(json.loads(line))

    def send(self, message) -> None:
        self.proc.stdin.write((message if isinstance(message, bytes) else json.dumps(message).encode("ascii")) + b"\n")
        self.proc.stdin.flush()

    def wait_replies(self, count: int, timeout: float | None = None) -> bool:
        return wait_until(lambda: len(self.replies) >= count or self.proc.poll() is not None,
                          timeout or self.timeout) and len(self.replies) >= count

    def close(self) -> str:
        """Ferme stdin, attend la fin du serveur ; '' s'il finit bien, sinon ce qui cloche."""
        self.proc.stdin.close()
        try:
            code = self.proc.wait(30)
        except subprocess.TimeoutExpired:
            self.proc.kill()
            self.proc.wait()
            code = "sans fin"
        self._reader.join(10)
        stderr = self.proc.stderr.read().decode("utf-8", "replace")
        self.proc.stdout.close()
        self.proc.stderr.close()
        return "" if code == 0 and not stderr else f"serveur : code {code}, stderr {stderr}"


def wait_until(condition, timeout: float) -> bool:
    end = time.monotonic() + timeout
    while not condition():
        if time.monotonic() > end:
            return False
        time.sleep(0.01)
    return True


def calls_for_reply(message) -> bool:
    if isinstance(message, bytes):
        return True
    if isinstance(message, list):
        return any(not isinstance(m, dict) or calls_for_reply(m) for m in message)
    return "result" not in message and ("id" in message or "jsonrpc" not in message)


def session(c: Checks, lines: list, server: Path = SERVER, **env: str) -> list:
    """Reponses d'une session ou `lines` (objets, listes ou octets bruts) sont envoyees d'un trait."""
    s = Session(c, server, **env)
    for line in lines:
        s.send(line)
    s.wait_replies(sum(map(calls_for_reply, lines)))
    problem = s.close()
    return [{"panne": problem}] if problem else s.replies


def request(msg_id, method: str, **params) -> dict:
    return {"jsonrpc": "2.0", "id": msg_id, "method": method, "params": params}


def tool_call(msg_id, tool: str, arguments: dict) -> dict:
    return request(msg_id, "tools/call", name=tool, arguments=arguments)


def call(c: Checks, tool: str, arguments, **env: str):
    """(isError, texte) d'un appel d'outil ; (None, reponse) si la reponse n'est pas un resultat d'outil."""
    replies = session(c, [request(1, "tools/call", name=tool, arguments=arguments)], **env)
    try:
        result = replies[0]["result"]
        return result["isError"], result["content"][0]["text"]
    except (KeyError, IndexError):
        return None, str(replies)


def check_mcp(c: Checks) -> None:
    source = c.path("寺院.obj")
    replies = session(c, [
        request(1, "initialize", protocolVersion="2025-06-18", capabilities={}, clientInfo={"name": "t", "version": "0"}),
        {"jsonrpc": "2.0", "method": "notifications/initialized"},
        request("liste", "tools/list"),
        request(3, "tools/call", name="convert", arguments={"input": source, "output": c.path("mcp été.glb"), "scale": 2}),
        request(4, "tools/call", name="info", arguments={"input": c.path("mcp été.glb")}),
        request(5, "tools/call", name="formats"),
        request(6, "ping"),
    ])
    # Les appels d'outils se suivent ; les autres reponses n'attendent pas leur tour.
    order = [1, "liste", 3, 4, 5, 6]
    replies.sort(key=lambda r: order.index(r.get("id")) if r.get("id") in order else -1)
    ok = [r.get("id") for r in replies] == order and all("result" in r for r in replies)
    c.check("session : une reponse par requete, aucune a la notification", ok, replies)
    if ok:
        results = [r["result"] for r in replies]
        tools = {t["name"]: t for t in results[1]["tools"]}
        docs = [json.loads(r["content"][0]["text"]) for r in results[2:5]]
        c.check("initialize", results[0]["protocolVersion"] == "2025-06-18" and "tools" in results[0]["capabilities"]
                and results[0]["serverInfo"]["name"] == "cgmesh", results[0])
        c.check("tools/list", set(tools) == {"convert", "info", "formats"}
                and all(t["inputSchema"]["additionalProperties"] is False for t in tools.values()), tools)
        c.check("tools/call convert", docs[0]["ok"] and docs[0]["scale"] == 2
                and abs(docs[0]["written_dimensions"]["z"] - 0.06) < 1e-9 and os.path.exists(c.path("mcp été.glb")), docs[0])
        c.check("tools/call info", docs[1]["triangles"] == 6 and near(docs[1]["dimensions"], {"x": 20, "y": 40, "z": 60, "unit": "mm"}), docs[1])
        c.check("tools/call formats", docs[2]["ok"] and docs[2]["read"], docs[2])

    codes = [
        ("JSON illisible", b"{", -32700), ("octets non UTF-8", b'{"a": "\xff"}', -32700), ("NaN", b'{"id": NaN}', -32700),
        ("imbrication", b"[" * 100_000, -32700), ("scalaire", b"3", -32600), ("lot vide", b"[]", -32600),
        ("sans jsonrpc", {"id": 1, "method": "ping"}, -32600), ("id objet", {"jsonrpc": "2.0", "id": {}, "method": "ping"}, -32600),
        ("methode absente", {"jsonrpc": "2.0", "id": 1}, -32600), ("methode inconnue", request(1, "tools/lancer"), -32601),
        ("params liste", {"jsonrpc": "2.0", "id": 1, "method": "ping", "params": [1]}, -32602),
        ("outil inconnu", request(1, "tools/call", name="rm"), -32602),
        ("outil non chaine", request(1, "tools/call", name=["info"]), -32602),
        ("arguments liste", request(1, "tools/call", name="info", arguments=[1]), -32602),
    ]
    # Une seule session : chaque message fautif laisse le serveur repondre au suivant.
    replies = session(c, [m for _, m, _ in codes] + [request(99, "ping")])
    replies.sort(key=lambda r: r.get("id") == 99)
    for (name, _, code), reply in zip(codes, replies + [{}] * len(codes)):
        c.check(f"JSON-RPC : {name}", isinstance(reply, dict) and reply.get("error", {}).get("code") == code, reply)
    c.check("JSON-RPC : le serveur repond encore", replies[-1].get("id") == 99 and "result" in replies[-1], replies[-1])

    replies = session(c, [
        {"jsonrpc": "2.0", "method": "methode/inconnue"}, {"jsonrpc": "2.0", "id": 5, "result": {}},
        [{"jsonrpc": "2.0", "method": "notifications/x"}],
        [request(1, "ping"), {"jsonrpc": "2.0", "method": "notifications/x"}, 7, request(2, "inconnue")]])
    c.check("JSON-RPC : notifications muettes, lot", len(replies) == 1 and isinstance(replies[0], list)
            and [(r["id"], r.get("error", {}).get("code")) for r in replies[0]] == [(1, None), (None, -32600), (2, -32601)],
            replies)

    out = c.path("mcp non.glb")
    base = {"input": source, "output": out}
    for name, args in {
        "input absent": {"output": out}, "argument inconnu": {**base, "force": True}, "input nombre": {**base, "input": 3},
        "input vide": {**base, "input": ""}, "octet nul": {**base, "input": "a\0b"}, "scale chaine": {**base, "scale": "2"},
        "scale nul": {**base, "scale": 0}, "scale booleen": {**base, "scale": True}, "scale demesure": {**base, "scale": 10 ** 400},
        "overwrite chaine": {**base, "overwrite": "true"},
    }.items():
        error, text = call(c, "convert", args)
        c.check(f"arguments refuses : {name}", error is True and not os.path.exists(out), text)

    c.write("deja.glb", "ancien")
    error, text = call(c, "convert", {"input": source, "output": c.path("deja.glb")})
    c.check("ecrasement refuse par defaut", error is True and "output-exists" in text and c.read("deja.glb") == b"ancien", text)
    error, text = call(c, "convert", {"input": source, "output": c.path("deja.glb"), "overwrite": True})
    c.check("ecrasement demande", error is False and c.read("deja.glb")[:4] == b"glTF", text)
    error, text = call(c, "convert", {"input": "-tiret.obj", "output": "--scale.glb"})
    c.check("noms en - transmis comme fichiers", error is False and os.path.exists(c.path("--scale.glb")), text)
    error, text = call(c, "info", {"input": 'a" & calc & ".obj'})
    c.check("metacaracteres du shell sans effet", error is True and "input-not-found" in text, text)
    error, text = call(c, "info", {"input": "\ud800.obj"})
    c.check("demi-substitut dans un nom", error is True, text)

    c.write("nombreux.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\n" + "".join(f"o objet_{i}\nf 1 2 3\n" for i in range(3000)))
    error, text = call(c, "info", {"input": c.path("nombreux.obj")})
    doc = json.loads(text) if error is False else {}
    c.check("sortie bornee", len(text) <= 60_000 and doc.get("mesh_count") == 3000
            and len(doc["meshes"]) + doc["meshes_omitted"] == 3000, text)

    error, text = call(c, "formats", {}, CGMESH_CLI=c.path("absent.exe"))
    c.check("executable absent : comment le compiler", error is True and "ENABLE_CGMESH_CLI" in text, text)
    error, text = call(c, "formats", {}, CGMESH_CLI=sys.executable)
    c.check("executable qui ne rend pas de JSON", error is True and "sans rendre de JSON" in text, text)


def check_mcp_discovery(c: Checks) -> None:
    # Copie du serveur dans un depot factice : Release est preferee a un Debug plus recent.
    root = Path(c.dir, "depot")
    server = root / "cgmesh-cli" / "mcp" / SERVER.name
    server.parent.mkdir(parents=True)
    server.write_bytes(SERVER.read_bytes())
    release, debug = (root / "build" / tree / "cgmesh-cli" / config / Path(c.exe).name
                      for tree, config in (("a", "Release"), ("b", "Debug")))
    for exe, age in ((release, 1000), (debug, 0)):
        exe.parent.mkdir(parents=True)
        exe.write_bytes(b"pas un programme")
        os.utime(exe, (time.time() - age,) * 2)
    text = str(session(c, [tool_call(1, "formats", {})], server, CGMESH_CLI=""))
    c.check("executable de Release prefere", "Release" in text and "Debug" not in text, text)
    error, text = call(c, "formats", {})
    c.check("formats rend l'executable", error is False and json.loads(text).get("executable") == c.exe, text)


def write_grid(c: Checks, name: str, n: int) -> str:
    """OBJ de 2 n^2 triangles environ, dont la conversion dure assez pour etre interrompue."""
    rows = [f"v {i} {j} 0\n" for i in range(n) for j in range(n)]
    rows += [f"f {i * n + j + 1} {i * n + j + 2} {(i + 1) * n + j + 2} {(i + 1) * n + j + 1}\n"
             for i in range(n - 1) for j in range(n - 1)]
    return c.write(name, "".join(rows))


def check_mcp_interruptions(c: Checks) -> None:
    source = write_grid(c, "grille.obj", 700)
    durations = {}
    for ext in ("obj", "glb"):
        start = time.monotonic()
        code, doc = c.run("convert", source, c.path("duree." + ext))
        durations[ext] = time.monotonic() - start
        c.check(f"grille convertie en .{ext}", code == 0, doc)
    print(f"      durees : .obj {durations['obj']:.2f} s, .glb {durations['glb']:.2f} s")

    def parts(stem: str) -> list:
        return [n for n in os.listdir(c.dir) if n.startswith(stem) and n.endswith(".part")]

    def nothing_written(stem: str) -> bool:
        """Rien n'apparait, meme en laissant a un processus survivant le temps de finir."""
        time.sleep(2 * max(durations.values()))
        return not [n for n in os.listdir(c.dir) if n.startswith(stem)]

    # Ping pendant un appel, puis annulation pendant l'ecriture.
    s = Session(c)
    s.send(tool_call(1, "convert", {"input": source, "output": c.path("annule.obj")}))
    s.send(tool_call(2, "convert", {"input": source, "output": c.path("jamais.obj")}))
    writing = wait_until(lambda: parts("annule"), c.timeout)
    s.send(request("p", "ping"))
    c.check("ping pendant un appel", writing and s.wait_replies(1) and s.replies[0].get("id") == "p"
            and parts("annule"), s.replies)
    for msg_id in (2, 1, 77, {"a": 1}):
        s.send({"jsonrpc": "2.0", "method": "notifications/cancelled", "params": {"requestId": msg_id}})
    s.send({"jsonrpc": "2.0", "method": "notifications/cancelled"})
    s.send(tool_call(3, "formats", {}))
    c.check("annulation : le serveur passe a l'appel suivant", s.wait_replies(2) and s.replies[1].get("id") == 3, s.replies)
    c.check("annulation : aucun fichier", nothing_written("annule") and nothing_written("jamais"), os.listdir(c.dir))
    problem = s.close()
    c.check("annulation : aucune reponse", not problem and [r.get("id") for r in s.replies] == ["p", 3], (problem, s.replies))

    # Delai depasse pendant l'ecriture : le .part d'un autre programme reste.
    c.write("lent.obj.7.part", "autre")
    # La duree varie avec la charge : le delai se resserre jusqu'a tomber dans l'ecriture.
    writing, text = False, ""
    for factor in (1.0, 0.85, 0.7, 0.55, 0.4):
        s = Session(c, CGMESH_MCP_TIMEOUT=str(factor * durations["obj"]))
        s.send(tool_call(1, "convert", {"input": source, "output": c.path("lent.obj")}))
        writing = wait_until(lambda: len(parts("lent")) > 1 or s.replies, c.timeout) and not s.replies
        s.wait_replies(1)
        text = str(s.replies)
        s.close()
        if os.path.exists(c.path("lent.obj")):   # fini avant l'arret
            os.remove(c.path("lent.obj"))
        elif writing and "delai" in text:
            break
    c.check("delai depasse pendant l'ecriture", writing and "delai" in text, text)
    c.check("delai depasse : seuls les .part de l'appel sont supprimes", parts("lent") == ["lent.obj.7.part"]
            and not os.path.exists(c.path("lent.obj")), parts("lent"))
    os.remove(c.path("lent.obj.7.part"))
    c.check("delai depasse : processus arrete", nothing_written("lent"), os.listdir(c.dir))

    # stdin ferme pendant l'ecriture.
    s = Session(c)
    s.send(tool_call(1, "convert", {"input": source, "output": c.path("ferme.obj")}))
    writing = wait_until(lambda: parts("ferme"), c.timeout)
    start = time.monotonic()
    problem = s.close()
    c.check("stdin ferme : le serveur finit sans repondre", writing and not problem and not s.replies
            and time.monotonic() - start < 10, (writing, problem, s.replies))
    c.check("stdin ferme : aucun fichier", nothing_written("ferme"), os.listdir(c.dir))

    # Serveur tue pendant la lecture : rien n'est encore ecrit, et rien ne doit l'etre.
    s = Session(c)
    s.send(tool_call(1, "convert", {"input": source, "output": c.path("tue.glb")}))
    time.sleep(0.5 * durations["glb"])
    running = not s.replies
    s.proc.kill()
    s.close()
    c.check("serveur tue : aucun fichier", running and nothing_written("tue"), os.listdir(c.dir))


def main() -> int:
    sys.stdout.reconfigure(encoding="utf-8", errors="backslashreplace")
    parser = argparse.ArgumentParser(description="Controle de cgmesh-cli et de son serveur MCP.")
    parser.add_argument("exe", help="chemin de cgmesh-cli (ou cgmesh-cli.exe)")
    parser.add_argument("--timeout", type=float, default=120.0, help="delai maximal d'un appel, en secondes (defaut : 120)")
    args = parser.parse_args()
    if not args.timeout > 0:
        parser.error("--timeout doit etre positif")
    exe = os.path.abspath(args.exe)
    if not os.path.isfile(exe):
        parser.error("executable introuvable : " + exe)

    with tempfile.TemporaryDirectory(prefix="cgmesh_cli_") as directory:
        c = Checks(exe, os.path.realpath(directory), args.timeout)
        c.write("base.mtl", MTL)
        for step in (check_formats, check_convert, check_scale, check_refusals, check_command_line,
                     check_inputs, check_messages, check_companions, check_paths, check_mcp, check_mcp_discovery,
                     check_mcp_interruptions):
            try:
                step(c)
            except Exception as e:  # une etape interrompue compte comme un echec
                c.check(step.__name__ + " interrompu", False, repr(e))
    passed = sum(c.results)
    print(passed, "verts sur", len(c.results))
    return 0 if passed == len(c.results) else 1


if __name__ == "__main__":
    sys.exit(main())
