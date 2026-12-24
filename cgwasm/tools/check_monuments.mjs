// Mesure des monuments de « Greek Temple » dans le module maker, sous Node.
//
// Usage : node cgwasm/tools/check_monuments.mjs <répertoire de maker.js>
//
// Pour chaque monument (Hephaistos, Ares, Parthenon), Interior coché puis
// décoché : meshDataCreased (Regenerate, sommets dédoublés aux arêtes vives,
// normales), temps de l'appel, nombre de triangles, sommets rendus, taille du
// tas WebAssembly après l'appel (heapSizeBytes : le tas ne rend pas sa mémoire,
// la valeur est le plus haut atteint jusque-là), octets alloués juste après
// l'appel puis après releaseMeshDataCreased (heapUsedBytes), avertissements.
//
// Échoue (code 1) si un nombre de triangles diffère de celui du natif
// (TEST_cgarchi_parameterized_greek_temple*, opus.cli), si une génération
// rend une erreur, si un avertissement attendu manque, ou si les normales ne
// sont pas parallèles aux positions. Code 2 : usage.

import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import path from "node:path";
import { performance } from "node:perf_hooks";

const webDir = process.argv[2];
if (!webDir) {
  process.stderr.write("usage : node check_monuments.mjs <répertoire de maker.js>\n");
  process.exit(2);
}

/** Triangles mesurés en natif (MSVC, tests de parameterized_greek_temple ; Parthénon, krepis, 46 colonnes, entablement, fronton, cella, porches, frise de la cella, murs transversaux élevés, colonnade du naos, plafonds des ptéra est, ouest, nord et sud, plafonds des porches, deux simas rampantes, couverture des pans et égout ; sans Interior, l'extérieur, ses deux simas, sa couverture des pans et son égout ; Release, opus et TU ; fronton, cella, porches, frise, murs élevés, colonnade, plafonds, simas, couverture et égout non mesurés dans maker). */
const NATIVE_FACES = {
  "Hephaistos/1": 1639140,
  "Hephaistos/0": 1016552,
  "Ares/1": 48,
  "Ares/0": 48,
  "Parthenon/1": 2873562,
  "Parthenon/0": 1498650,
};
const PARTIAL = /^monument partiel : construit \(document\) : krepis(, [^;]+)? ; absentes du document : /;
const HEAVY = /^maillage lourd : \d+ faces \(au-dela de 300000\)/;

const { default: createMakerModule } = await import(pathToFileURL(path.resolve(webDir, "maker.js")).href);
const bytes = readFileSync(path.resolve(webDir, "maker.wasm"));
const Module = await new Promise((resolve, reject) => {
  createMakerModule({
    instantiateWasm(imports, done) {
      WebAssembly.instantiate(bytes, imports).then((r) => done(r.instance, r.module)).catch(reject);
      return {};
    },
  }).then(resolve, reject);
});

for (const f of ["meshDataCreased", "releaseMeshDataCreased", "heapSizeBytes", "heapUsedBytes", "shapeWarnings", "shapeError"]) {
  if (typeof Module[f] !== "function") {
    process.stderr.write(`check_monuments : binding ${f} absent du module\n`);
    process.exit(1);
  }
}

const mib = (n) => Math.round((n / 1048576) * 10) / 10;
const failures = [];
const rows = [];
const heapAtStart = Module.heapSizeBytes();
const order = (process.env.CHECK_MONUMENTS_ORDER ?? "Hephaistos,Ares,Parthenon").split(",");

for (const monument of order) {
  for (const interior of [1, 0]) {
    const key = `${monument}/${interior}`;
    const id = Module.createShape("Greek Temple");
    if (id < 0) {
      failures.push("Greek Temple absente du catalogue");
      break;
    }
    const params = JSON.parse(Module.getParams(id));
    const choices = params.find((p) => p.id === "Monument")?.choices ?? [];
    const index = choices.indexOf(monument);
    if (index < 0 || !Module.setParam(id, "Monument", index) || !Module.setParam(id, "Interior", interior)) {
      failures.push(`${key} : paramètres refusés`);
      Module.destroyShape(id);
      continue;
    }
    const t0 = performance.now();
    const data = Module.meshDataCreased(id, 22);
    const ms = Math.round(performance.now() - t0);
    const nf = data.nf;
    const nv = data.nv;
    const normalsOk = data.normals.length === data.positions.length;
    const heap = Module.heapSizeBytes();
    const usedWithBuffers = Module.heapUsedBytes();
    Module.releaseMeshDataCreased();
    const usedAfterRelease = Module.heapUsedBytes();
    const warnings = Module.shapeWarnings(id);
    const error = Module.shapeError(id);
    Module.destroyShape(id);

    rows.push({ key, nf, nv, ms, heapMiB: mib(heap), usedMiB: mib(usedWithBuffers), usedAfterReleaseMiB: mib(usedAfterRelease), warnings });
    if (error) failures.push(`${key} : erreur « ${error} »`);
    if (nf !== NATIVE_FACES[key]) failures.push(`${key} : ${nf} triangles, ${NATIVE_FACES[key]} en natif`);
    if (!normalsOk) failures.push(`${key} : ${data.normals.length} composantes de normales pour ${data.positions.length} de positions`);
    const lines = warnings ? warnings.split("\n") : [];
    if (monument === "Ares" && !lines.some((l) => PARTIAL.test(l))) failures.push(`${key} : avertissement de monument partiel absent`);
    if (monument !== "Ares" && lines.some((l) => PARTIAL.test(l))) failures.push(`${key} : ${monument} dit partiel`);
    if ((nf > 300000) !== lines.some((l) => HEAVY.test(l))) failures.push(`${key} : avertissement de taille incohérent (${nf} triangles)`);
  }
}

process.stdout.write(`${JSON.stringify({ heapAtStartMiB: mib(heapAtStart), rows, failures }, null, 2)}\n`);
if (failures.length) {
  for (const f of failures) process.stderr.write(`ÉCHEC : ${f}\n`);
  process.exit(1);
}
process.stderr.write("check_monuments : triangles égaux au natif, avertissements présents\n");
