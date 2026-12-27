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
// Chaque cas est fait à Materials = No, puis Yes : mêmes triangles, un groupe par
// matière attendue (material_groups.mjs).
//
// Échoue (code 1) si un nombre de triangles diffère de celui du natif
// (TEST_cgarchi_parameterized_greek_temple*, opus.cli), si une génération
// rend une erreur, si un avertissement attendu manque, si les normales ne sont
// pas parallèles aux positions, ou si une matière est mal posée. Code 2 : usage.

import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import path from "node:path";
import { performance } from "node:perf_hooks";
import { materialGroupFailures, TEMPLE_MATTERS, templeMatterFailures } from "./material_groups.mjs";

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

const copy = (d) => ({
  positions: new Float32Array(d.positions),
  indices: new Uint32Array(d.indices),
  normals: new Float32Array(d.normals),
  groups: d.groups,
  materials: d.materials,
});

function measure(id, monument, interior, materials) {
  const key = `${monument}/${interior}`, label = `${key}, Materials=${materials}`;
  if (!Module.setParam(id, "Interior", interior) || !Module.setParam(id, "Materials", materials)) {
    failures.push(`${label} : paramètres refusés`);
    return null;
  }
  const t0 = performance.now();
  const data = Module.meshDataCreased(id, 22);
  const ms = Math.round(performance.now() - t0);
  const { nf, nv } = data;
  const heap = Module.heapSizeBytes();
  const usedWithBuffers = Module.heapUsedBytes();
  const mesh = copy(data);
  Module.releaseMeshDataCreased();
  const usedAfterRelease = Module.heapUsedBytes();
  const warnings = Module.shapeWarnings(id);
  const error = Module.shapeError(id);

  rows.push({ label, nf, nv, ms, matters: mesh.materials.map((m) => m.name).join(), heapMiB: mib(heap),
              usedMiB: mib(usedWithBuffers), usedAfterReleaseMiB: mib(usedAfterRelease), warnings });
  if (error) failures.push(`${label} : erreur « ${error} »`);
  if (nf !== NATIVE_FACES[key]) failures.push(`${label} : ${nf} triangles, ${NATIVE_FACES[key]} en natif`);
  if (mesh.normals.length !== mesh.positions.length)
    failures.push(`${label} : ${mesh.normals.length} composantes de normales pour ${mesh.positions.length} de positions`);
  const lines = warnings ? warnings.split("\n") : [];
  if (monument === "Ares" && !lines.some((l) => PARTIAL.test(l))) failures.push(`${label} : avertissement de monument partiel absent`);
  if (monument !== "Ares" && lines.some((l) => PARTIAL.test(l))) failures.push(`${label} : ${monument} dit partiel`);
  if ((nf > 300000) !== lines.some((l) => HEAVY.test(l))) failures.push(`${label} : avertissement de taille incohérent (${nf} triangles)`);
  return mesh;
}

for (const monument of order) {
  for (const interior of [1, 0]) {
    const id = Module.createShape("Greek Temple");
    if (id < 0) {
      failures.push("Greek Temple absente du catalogue");
      break;
    }
    const params = JSON.parse(Module.getParams(id));
    const index = (params.find((p) => p.id === "Monument")?.choices ?? []).indexOf(monument);
    if (index < 0 || !Module.setParam(id, "Monument", index)) {
      failures.push(`${monument} : monument refusé`);
      Module.destroyShape(id);
      continue;
    }
    const plain = measure(id, monument, interior, 1), dressed = measure(id, monument, interior, 0);
    Module.destroyShape(id);
    if (!plain || !dressed) continue;
    const label = `${monument}/${interior}`;
    if (plain.groups.length !== 0) failures.push(`${label}, Materials=1 : ${plain.groups.length} groupes`);
    failures.push(...materialGroupFailures(label, plain, dressed, TEMPLE_MATTERS[monument][interior]));
    failures.push(...templeMatterFailures(label, monument, dressed));
  }
}

process.stdout.write(`${JSON.stringify({ heapAtStartMiB: mib(heapAtStart), rows, failures }, null, 2)}\n`);
if (failures.length) {
  for (const f of failures) process.stderr.write(`ÉCHEC : ${f}\n`);
  process.exit(1);
}
process.stderr.write("check_monuments : triangles égaux au natif, avertissements présents\n");
