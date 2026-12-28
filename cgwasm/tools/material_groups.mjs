// Contrôle des matières rendues par meshDataCreased(id, angle) : `groups` et
// `materials`, comparés au maillage de meshData.
//
// Fonctions pures, sans module : elles se vérifient sur des objets simulés
// (`node cgwasm/tools/material_groups.mjs --self-test`). check_module.mjs les
// applique à chaque forme du catalogue.

import { pathToFileURL } from "node:url";

// Empreinte sur 53 bits des neuf coordonnées simple précision de chaque triangle ; -0
// vaut 0. Un nombre par triangle : les monuments en ont plus d'un million.
function triangleHashes(mesh) {
  const float = new Float32Array(1), bits = new Uint32Array(float.buffer);
  const out = new Float64Array(mesh.indices.length / 3);
  for (let t = 0; t < out.length; t++) {
    let a = 0x811c9dc5, b = 0x9e3779b9;
    for (let k = 0; k < 3; k++) {
      const v = 3 * mesh.indices[3 * t + k];
      for (let c = 0; c < 3; c++) {
        float[0] = mesh.positions[v + c] + 0;
        a = Math.imul(a ^ bits[0], 0x01000193); a ^= a >>> 15;
        b = Math.imul(b ^ bits[0], 0x5bd1e995); b ^= b >>> 13;
      }
    }
    out[t] = (a >>> 0) * 0x200000 + (b >>> 11);
  }
  return out;
}

// `plain` : meshData ; `creased` : meshDataCreased. Plages contiguës, dans l'ordre,
// couvrant tous les indices, une par matériau ; mêmes triangles que `plain`, et dans
// le même ordre s'il n'y a pas de groupe. `names` : noms attendus, dans l'ordre ;
// absent, le nombre de groupes et leurs noms sont libres.
export function materialGroupFailures(label, plain, creased, names) {
  const { groups, materials } = creased;
  if (!Array.isArray(groups) || !Array.isArray(materials)) return [`${label} : groups ou materials absent`];
  const failures = [];
  if (groups.length !== materials.length) failures.push(`${label} : ${groups.length} groupes, ${materials.length} matériaux`);
  let end = 0;
  groups.forEach((g, i) => {
    if (g.start !== end || !(g.count > 0) || g.count % 3 !== 0) failures.push(`${label} : groupe ${i} mal placé (${g.start}, ${g.count})`);
    if (g.material !== i) failures.push(`${label} : groupe ${i} de matériau ${g.material}`);
    end = g.start + g.count;
  });
  if (groups.length > 0 && end !== creased.indices.length) failures.push(`${label} : groupes jusqu'à ${end}, ${creased.indices.length} indices`);
  if (creased.indices.length !== plain.indices.length) {
    failures.push(`${label} : ${creased.indices.length} indices, ${plain.indices.length} dans meshData`);
  } else {
    const expected = triangleHashes(plain), got = triangleHashes(creased);
    if (groups.length > 0) { expected.sort(); got.sort(); }   // les groupes déplacent les triangles
    const t = expected.findIndex((h, i) => h !== got[i]);
    if (t >= 0)
      failures.push(groups.length > 0 ? `${label} : triangles différents de ceux de meshData`
                                      : `${label} : triangle ${t} différent de celui de meshData`);
  }
  if (names) {
    const found = materials.map((m) => m.name).join();
    if (found !== names.join()) failures.push(`${label} : matériaux « ${found} », attendus « ${names.join()} »`);
  }
  return failures;
}

export const CHURCH = "Romanesque Church";
export const BASILICA = "Romanesque Basilica";

// Ordre de première rencontre : le mur de nef de la basilique donne d'abord son
// parement sous l'appentis.
export const ROMAN_MATTERS = {
  [CHURCH]: ["dallage", "pierre_taillee", "moellon", "enduit", "tuile"],
  [BASILICA]: ["dallage", "pierre_taillee", "enduit", "moellon", "tuile"],
};

// Église et basilique : le groupe `dallage` contient exactement les triangles qui ne dépassent
// pas le sol (z = 0) ; ceux de `tuile` sont au-dessus de 3 m.
export function romanMatterFailures(label, creased) {
  const failures = [];
  creased.groups.forEach((g, i) => {
    const name = creased.materials[i]?.name;
    let wrong = 0;
    for (let c = g.start; c + 2 < g.start + g.count; c += 3) {
      const z = [0, 1, 2].map((k) => creased.positions[3 * creased.indices[c + k] + 2]);
      // Ni le pied d'un mur, dans le plan du sol, ni celui des murs à arcades, pris
      // jusqu'à 0,1 m dans la dalle épaisse de 0,2 m, ne sont du dallage.
      const low = Math.min(...z), sunk = low < -1e-4 && low > -0.15;
      const paving = Math.max(...z) <= 1e-4 && !sunk && creased.normals[3 * creased.indices[c] + 2] > -0.5;
      if (name === "dallage" ? Math.max(...z) > 1e-4 : paving) wrong++;
      else if (name === "tuile" && Math.min(...z) < 3) wrong++;
    }
    if (wrong > 0) failures.push(`${label} : ${wrong} triangle(s) mal rangé(s) dans « ${name} »`);
  });
  return failures;
}

export const THOLOS = "Tholos";

// Ordre de première rencontre, celui de construction des pièces : l'enduit de la
// cella (Type = 1) ou du dessous du cône (Roof = 1) précède la tuile ; la coupole du
// monoptère donne son extrados d'abord.
export const tholosMatters = (type, roof) =>
  ["pierre_taillee", "dallage", "marbre", ...(type === 0 && roof === 0 ? ["tuile", "enduit"] : ["enduit", "tuile"])];

// Tholos : le groupe `dallage` contient exactement les triangles du dessus du
// stylobate (z = 0, normale vers le haut) ; ce qui est dessous est en pierre
// taillée.
export function tholosMatterFailures(label, creased) {
  const failures = [];
  creased.groups.forEach((g, i) => {
    const name = creased.materials[i]?.name;
    let wrong = 0;
    for (let c = g.start; c < g.start + g.count; c += 3) {
      const z = [0, 1, 2].map((k) => creased.positions[3 * creased.indices[c + k] + 2]);
      const floor = z.every((h) => Math.abs(h) < 1e-6) && creased.normals[3 * creased.indices[c] + 2] > 0.5;
      if ((name === "dallage") !== floor) wrong++;
      else if (Math.min(...z) < -1e-6 && name !== "pierre_taillee") wrong++;
    }
    if (wrong > 0) failures.push(`${label} : ${wrong} triangle(s) mal rangé(s) dans « ${name} »`);
  });
  return failures;
}

export const TEMPLE = "Greek Temple";

// Matières de « Greek Temple » par monument et par Interior (0, 1), dans l'ordre de
// construction.
export const TEMPLE_MATTERS = {
  Hephaistos: [["marbre_pentelique", "poros"], ["marbre_pentelique", "poros", "marbre_paros"]],
  Ares: [["marbre_pentelique"], ["marbre_pentelique"]],
  Parthenon: [["marbre_pentelique", "pierre_piree", "marbre_paros"], ["marbre_pentelique", "pierre_piree", "marbre_paros"]],
};

// Temple : la pierre des fondations (poros, pierre du Pirée) est sous toutes les
// autres ; les tuiles du Parthénon (marbre de Paros) sont dans le tiers supérieur.
export function templeMatterFailures(label, monument, creased) {
  const failures = [];
  const range = creased.groups.map((g) => {
    let low = Infinity, high = -Infinity;
    for (let c = g.start; c < g.start + g.count; c++) {
      const z = creased.positions[3 * creased.indices[c] + 2];
      low = Math.min(low, z);
      high = Math.max(high, z);
    }
    return { low, high };
  });
  const names = creased.materials.map((m) => m.name);
  const base = names.findIndex((n) => n === "poros" || n === "pierre_piree");
  if (base >= 0 && range.some((r, i) => i !== base && r.low < range[base].high - 1))
    failures.push(`${label} : « ${names[base]} » monte à ${range[base].high} mm, au-dessus du pied d'une autre matière`);
  const low = Math.min(...range.map((r) => r.low)), high = Math.max(...range.map((r) => r.high));
  const tiles = monument === "Parthenon" ? names.indexOf("marbre_paros") : -1;
  if (tiles >= 0 && range[tiles].low < low + (2 / 3) * (high - low))
    failures.push(`${label} : « marbre_paros » descend à ${range[tiles].low} mm`);
  return failures;
}

function selfTest() {
  const positions = [0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 5, 1, 0, 5, 1, 1, 5];
  const plain = { positions, indices: [4, 5, 6, 0, 1, 2, 0, 2, 3] };
  const sorted = [0, 1, 2, 0, 2, 3, 4, 5, 6];
  const two = [{ start: 0, count: 6, material: 0 }, { start: 6, count: 3, material: 1 }];
  const ab = [{ name: "a" }, { name: "b" }];
  const mesh = (indices, groups, materials) => ({ positions, indices, groups, materials });
  const cases = [
    ["groupée", mesh(sorted, two, ab), ["a", "b"], 0],
    ["sans matériau", mesh(plain.indices, [], []), [], 0],
    ["sans matériau, triangles déplacés", mesh(sorted, [], []), [], 1],
    ["groupes perdus", mesh(plain.indices, [], []), ["a", "b"], 1],
    ["trou entre deux groupes", mesh(sorted, [two[0], { start: 7, count: 3, material: 1 }], ab), ["a", "b"], 2],
    ["dernier groupe manquant", mesh(sorted, [two[0]], [ab[0]]), ["a"], 1],
    ["triangle remplacé", mesh([0, 1, 2, 0, 1, 2, 4, 5, 6], two, ab), ["a", "b"], 1],
    ["noms échangés", mesh(sorted, two, [ab[1], ab[0]]), ["a", "b"], 1],
    ["matériau en trop", mesh(sorted, two, [...ab, { name: "c" }]), ["a", "b", "c"], 1],
    ["champs absents", { positions, indices: sorted }, undefined, 1],
  ];
  let bad = 0;
  for (const [label, creased, names, expected] of cases) {
    const got = materialGroupFailures("Simulée", plain, creased, names).length;
    if (got !== expected) bad += 1;
    process.stdout.write(`${got === expected ? "ok  " : "FAUX"} ${label} : ${got} échec(s), ${expected} attendu(s)\n`);
  }

  // Un triangle horizontal, tourné vers le haut, par altitude ; un groupe chacun.
  const stack = (heights, names) => ({
    positions: heights.flatMap((z) => [0, 0, z, 1, 0, z, 0, 1, z]),
    normals: heights.flatMap(() => [0, 0, 1, 0, 0, 1, 0, 0, 1]),
    indices: heights.flatMap((_, i) => [3 * i, 3 * i + 1, 3 * i + 2]),
    groups: heights.map((_, i) => ({ start: 3 * i, count: 3, material: i })),
    materials: names.map((name) => ({ name })),
  });
  const placed = [
    ["tholos en ordre", tholosMatterFailures("", stack([-1, 0, 2], ["pierre_taillee", "dallage", "tuile"])), 0],
    ["tholos, sol en marbre", tholosMatterFailures("", stack([-1, 0, 2], ["pierre_taillee", "marbre", "tuile"])), 1],
    ["tholos, marche en tuile", tholosMatterFailures("", stack([-1, 0, 2], ["tuile", "dallage", "tuile"])), 1],
    ["église en ordre", romanMatterFailures("", stack([0, 4, 9], ["dallage", "enduit", "tuile"])), 0],
    ["église, sol en moellon", romanMatterFailures("", stack([0, 4, 9], ["moellon", "enduit", "tuile"])), 1],
    ["basilique, pied de mur dans la dalle", romanMatterFailures("", stack([0, -0.1, 9], ["dallage", "enduit", "tuile"])), 0],
    ["église, dallage en l'air", romanMatterFailures("", stack([0, 4, 9], ["dallage", "dallage", "tuile"])), 1],
    ["église, tuile basse", romanMatterFailures("", stack([0, 2, 9], ["dallage", "tuile", "tuile"])), 1],
    ["temple en ordre", templeMatterFailures("", "Parthenon", stack([0, 50, 90], ["pierre_piree", "marbre_pentelique", "marbre_paros"])), 0],
    ["temple, fondation en haut", templeMatterFailures("", "Hephaistos", stack([0, 50], ["marbre_pentelique", "poros"])), 1],
    ["temple, tuiles en bas", templeMatterFailures("", "Parthenon", stack([0, 50, 20], ["pierre_piree", "marbre_pentelique", "marbre_paros"])), 1],
  ];
  for (const [label, { length }, expected] of placed) {
    if (length !== expected) bad += 1;
    process.stdout.write(`${length === expected ? "ok  " : "FAUX"} ${label} : ${length} échec(s), ${expected} attendu(s)\n`);
  }
  process.exit(bad === 0 ? 0 : 1);
}

const runDirectly = process.argv[1] && pathToFileURL(process.argv[1]).href === import.meta.url;
if (runDirectly && process.argv[2] === "--self-test") selfTest();
