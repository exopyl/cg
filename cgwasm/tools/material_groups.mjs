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
export const VAULTED = "Romanesque Vaulted Church";
export const PROVENCE = "Romanesque Provencal Church";

// Matières dans l'ordre de première rencontre : le mur de nef de la basilique et celui de
// l'église voûtée donnent d'abord l'enduit de leur parement vers le bas-côté ; puis viennent la charpente, les vantaux, les vitrages et les cloches, s'ils y sont.
export function romanMatters(name, { framing = true, doors = false, glazing = false, bells = false } = {}) {
  const walls = name === PROVENCE ? ["enduit"] : name === CHURCH ? ["moellon", "enduit"] : ["enduit", "moellon"];   // Provence : murs de pierre taillée
  return [...new Set(["dallage", "pierre_taillee", ...walls, "tuile", ...(framing ? ["bois"] : []), ...(doors ? ["bois", "fer"] : []),
    ...(glazing ? ["verre", "fer"] : []), ...(bells ? ["bois", "bronze", "fer"] : [])])];
}

export const GOTHIC_CHURCH = "Gothic Church";

// Église gothique, dans l'ordre de première rencontre : les vitrages, puis la charpente, viennent en dernier.
export const gothicMatters = ({ glazing = false, framing = true } = {}) =>
  ["dallage", "moellon", "pierre_taillee", "ardoise", "enduit", ...(glazing ? ["verre", "fer"] : []), ...(framing ? ["bois"] : [])];

export const GOTHIC_SMALL_CHURCH = "Gothic Small Church";

// Petite église gothique, dans l'ordre de première rencontre.
export const smallChurchMatters = ({ glazing = false, framing = true, doors = true } = {}) =>
  [...new Set(["dallage", "moellon", "pierre_taillee", "enduit", "tuile", ...(doors ? ["bois", "fer"] : []), ...(framing ? ["bois"] : []), ...(glazing ? ["verre", "fer"] : [])])];

// Aux défauts de chaque forme.
export const ROMAN_MATTERS = {
  [CHURCH]: romanMatters(CHURCH, { doors: true, glazing: true, bells: true }),
  [BASILICA]: romanMatters(BASILICA),
  [GOTHIC_CHURCH]: gothicMatters(),
  [GOTHIC_SMALL_CHURCH]: smallChurchMatters(),
  [VAULTED]: romanMatters(VAULTED, { framing: false, doors: true, glazing: true }),
  [PROVENCE]: romanMatters(PROVENCE, { framing: false, doors: true }),
};

// Matières sans image : une couleur unie, même dans un modèle texturé.
const PLAIN_MATTERS = ["verre", "fer", "bronze", "ardoise"];

// Emprise en plan, en mètres, du sanctuaire relevé d'une église, marches comprises, et hauteur de son sol ;
// null sans marches. `params` : liste rendue par getParams. Cotes de `Sanctuaire` et `Marche` dans les grammaires.
const STEP_HEIGHT = 0.16, STEP_DEPTH = 0.32, INTO_WALL = 0.06;
export function sanctuaryOf(name, params) {
  const value = (id) => params.find((p) => p.id === id)?.value;
  const steps = value("Sanctuary steps");
  if (!(steps > 0)) return null;
  if (name === PROVENCE) {
    const nave = value("Bays") * value("Bay length") / 2, half = value("Apse diameter") / 2 + 0.05;
    return { west: nave + 0.05 - (steps - 1) * STEP_DEPTH, east: nave + 1.2 + half, half: half + 0.003 * (steps - 1), height: steps * 0.2 };
  }
  // Un transept pousse l'abside de sa largeur, d'un nu à l'autre, et du chœur.
  const east = name === BASILICA && value("Transept") === 0 ? value("Nave width") + 2 * value("Wall thickness") + value("Choir length") : 0;
  const arch = (name === CHURCH ? value("Length") : value("Bays") * value("Bay length")) / 2 + east, outside = arch + value("Wall thickness");
  const width = value("Apse diameter"), square = name === CHURCH && value("Sanctuary") === 0;
  return { west: Math.min(arch + 0.05, outside - 0.1 - (steps - 1) * STEP_DEPTH), east: outside + (square ? width : width / 2) + INTO_WALL,
    half: width / 2 + INTO_WALL, height: steps * STEP_HEIGHT };
}

// Édifices romans : le groupe `dallage` contient exactement les triangles qui ne dépassent
// pas le sol (z = 0), et, dans la seule emprise `sanctuary` (`sanctuaryOf`), ceux des marches et du sol relevé, qui doit y être ; ceux de `tuile` et de `bois` sont au-dessus de 3 m, hors du bois des vantaux, à moins
// d'un mètre des ferrures dont la plus basse est à 0,2 m du sol.
export function romanMatterFailures(label, creased, sanctuary = null) {
  const failures = [], corner = (c, k) => creased.positions[3 * creased.indices[c] + k];
  const low = [Infinity, Infinity], high = [-Infinity, -Infinity];
  creased.groups.forEach((g, i) => {
    if (creased.materials[i]?.name !== "fer") return;
    for (let c = g.start; c < g.start + g.count; c++)
      if (corner(c, 2) < 1) for (const k of [0, 1]) { low[k] = Math.min(low[k], corner(c, k)); high[k] = Math.max(high[k], corner(c, k)); }
  });
  const byDoor = (c) => [0, 1, 2].every((j) => [0, 1].every((k) => corner(c + j, k) > low[k] - 1 && corner(c + j, k) < high[k] + 1));
  const raised = (c, top) => sanctuary && top <= sanctuary.height + 1e-4 && [0, 1, 2].every((j) =>
    corner(c + j, 0) >= sanctuary.west - 1e-3 && corner(c + j, 0) <= sanctuary.east + 1e-3 && Math.abs(corner(c + j, 1)) <= sanctuary.half + 1e-3);
  let floored = !sanctuary;
  creased.groups.forEach((g, i) => {
    const name = creased.materials[i]?.name;
    let wrong = 0;
    for (let c = g.start; c + 2 < g.start + g.count; c += 3) {
      const z = [0, 1, 2].map((k) => creased.positions[3 * creased.indices[c + k] + 2]);
      // Ni le pied d'un mur, dans le plan du sol, ni celui des murs à arcades, pris
      // jusqu'à 0,1 m dans la dalle épaisse de 0,2 m, ne sont du dallage.
      const foot = Math.min(...z), sunk = foot < -1e-4 && foot > -0.15;
      const paving = Math.max(...z) <= 1e-4 && !sunk && creased.normals[3 * creased.indices[c] + 2] > -0.5;
      if (name === "dallage" && sanctuary && foot > sanctuary.height - 1e-4 && raised(c, Math.max(...z))) floored = true;
      if (name === "dallage" ? Math.max(...z) > 1e-4 && !raised(c, Math.max(...z)) : paving) wrong++;
      else if ((name === "tuile" || (name === "bois" && !byDoor(c))) && foot < 3) wrong++;
    }
    if (wrong > 0) failures.push(`${label} : ${wrong} triangle(s) mal rangé(s) dans « ${name} »`);
  });
  if (!floored) failures.push(`${label} : pas de dallage à ${sanctuary.height} m dans le sanctuaire`);
  return failures;
}

// Édifices romans, `Materials` = `Textured` : un couple d'UV fini par sommet et un
// PNG par matériau, ou sa couleur pour une matière sans image. Sinon : ni UV ni image.
export function romanTextureFailures(label, creased, textured) {
  const { uvs, nv, materials } = creased, failures = [];
  if (uvs?.length !== (textured ? 2 * nv : 0)) return [`${label} : ${uvs?.length} composantes d'UV pour ${nv} sommets`];
  if (uvs.some((x) => !Number.isFinite(x))) failures.push(`${label} : UV non finie`);
  for (const m of materials) {
    const png = m.kind === "image" && m.mime === "image/png" && [0x89, 0x50, 0x4e, 0x47].every((b, i) => m.bytes[i] === b);
    if (textured && !PLAIN_MATTERS.includes(m.name) ? !png : m.kind !== "color") failures.push(`${label} : « ${m.name} » de genre ${m.kind}`);
    if (![m.r, m.g, m.b].every((c) => c > 0 && c < 1)) failures.push(`${label} : « ${m.name} » sans teinte`);
  }
  return failures;
}

// Archive OBJ d'un modèle texturé : `loss` renseigné, et dans le MTL une couleur propre à chaque
// matière, jamais blanche. `mtl` : son texte.
export function flattenedObjFailures(label, loss, mtl, names) {
  const failures = loss ? [] : [`${label} : perte des images non déclarée`];
  const colours = new Map([...mtl.matchAll(/newmtl (\S+)([\s\S]*?)(?=newmtl|$)/g)]
    .map(([, name, body]) => [name, /^\s*Kd\s+(.+)$/m.exec(body)?.[1].trim().split(/\s+/).map(Number)]));
  for (const name of names) {
    const kd = colours.get(name);
    if (!kd || kd.length !== 3 || !kd.every((c) => c > 0 && c < 1)) failures.push(`${label} : « ${name} » de couleur ${kd}`);
  }
  if (new Set([...colours.values()].map(String)).size < names.length) failures.push(`${label} : matières de même couleur`);
  return failures;
}

// Opacité transmise : entre 0 et 1 exclus pour le verre, absente ou 1 pour toute autre
// matière, sur toutes les formes.
export function opacityFailures(label, materials = []) {
  const failures = [];
  for (const { name, opacity } of materials)
    if (name === "verre" ? !(opacity > 0 && opacity < 1) : (opacity ?? 1) !== 1) failures.push(`${label} : « ${name} » d'opacité ${opacity}`);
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
  const image = { name: "tuile", kind: "image", mime: "image/png", bytes: [0x89, 0x50, 0x4e, 0x47], r: 0.5, g: 0.5, b: 0.5 };
  const textured = { nv: 1, uvs: [0, 0], materials: [image] };
  const placed = [
    ["tholos en ordre", tholosMatterFailures("", stack([-1, 0, 2], ["pierre_taillee", "dallage", "tuile"])), 0],
    ["tholos, sol en marbre", tholosMatterFailures("", stack([-1, 0, 2], ["pierre_taillee", "marbre", "tuile"])), 1],
    ["tholos, marche en tuile", tholosMatterFailures("", stack([-1, 0, 2], ["tuile", "dallage", "tuile"])), 1],
    ["église en ordre", romanMatterFailures("", stack([0, 4, 9], ["dallage", "enduit", "tuile"])), 0],
    ["église, sol en moellon", romanMatterFailures("", stack([0, 4, 9], ["moellon", "enduit", "tuile"])), 1],
    ["basilique, pied de mur dans la dalle", romanMatterFailures("", stack([0, -0.1, 9], ["dallage", "enduit", "tuile"])), 0],
    ["église, dallage en l'air", romanMatterFailures("", stack([0, 4, 9], ["dallage", "dallage", "tuile"])), 1],
    ["église, sol du sanctuaire", romanMatterFailures("", stack([0, 0.32, 9], ["dallage", "dallage", "tuile"]), { west: 0, east: 1, half: 1, height: 0.32 }), 0],
    ["église, dallage relevé hors du sanctuaire", romanMatterFailures("", stack([0, 0.32, 9], ["dallage", "dallage", "tuile"]), { west: 0.5, east: 1, half: 1, height: 0.32 }), 2],
    ["église, dallage trop haut dans le sanctuaire", romanMatterFailures("", stack([0, 0.32, 0.48, 9], ["dallage", "dallage", "dallage", "tuile"]), { west: 0, east: 1, half: 1, height: 0.32 }), 1],
    ["église, sanctuaire sans son sol", romanMatterFailures("", stack([0, 9], ["dallage", "tuile"]), { west: 0, east: 1, half: 1, height: 0.32 }), 1],
    ["emprise, sanctuaire carré", Object.values(sanctuaryOf(CHURCH, Object.entries({ Length: 14, "Wall thickness": 0.9, "Apse diameter": 4.5, "Sanctuary steps": 2, Sanctuary: 0 })
      .map(([id, value]) => ({ id, value })))).map((x) => x.toFixed(2)).join() === "7.05,12.46,2.31,0.32" ? [] : ["emprise"], 0],
    ["emprise, basilique à transept", Object.values(sanctuaryOf(BASILICA, Object.entries({ Bays: 5, "Bay length": 5.2, "Nave width": 9, "Wall thickness": 0.9, "Apse diameter": 7, "Sanctuary steps": 2, Transept: 0, "Choir length": 6 })
      .map(([id, value]) => ({ id, value })))).map((x) => x.toFixed(2)).join() === "29.85,34.26,3.56,0.32" ? [] : ["emprise"], 0],
    ["emprise, église de Provence", Object.values(sanctuaryOf(PROVENCE, Object.entries({ Bays: 3, "Bay length": 5.7, "Apse diameter": 4.7, "Sanctuary steps": 5 })
      .map(([id, value]) => ({ id, value })))).map((x) => x.toFixed(2)).join() === "7.32,12.15,2.41,1.00" ? [] : ["emprise"], 0],
    ["matières de l'église de Provence", ROMAN_MATTERS[PROVENCE].join() === "dallage,pierre_taillee,enduit,tuile,bois,fer" ? [] : ["ordre"], 0],
    ["église, tuile basse", romanMatterFailures("", stack([0, 2, 9], ["dallage", "tuile", "tuile"])), 1],
    ["église, charpente en place", romanMatterFailures("", stack([0, 5, 9], ["dallage", "bois", "tuile"])), 0],
    ["église, bois à hauteur d'homme", romanMatterFailures("", stack([0, 2, 9], ["dallage", "bois", "tuile"])), 1],
    ["église, vantail", romanMatterFailures("", stack([0, 0.2, 9, 0.3], ["dallage", "bois", "tuile", "fer"])), 0],
    ["église, bois bas sans ferrure proche", romanMatterFailures("", stack([0, 0.2, 9, 3.3], ["dallage", "bois", "tuile", "fer"])), 1],
    ["matières de l'église gothique vitrée, sans charpente", gothicMatters({ glazing: true, framing: false }).slice(3).join() === "ardoise,enduit,verre,fer" ? [] : ["ordre"], 0],
    ["matières de la petite église gothique, sans vantaux", smallChurchMatters({ glazing: true, doors: false }).slice(5).join() === "bois,verre,fer" ? [] : ["ordre"], 0],
    ["matières de l'église", ROMAN_MATTERS[CHURCH].slice(5).join() === "bois,fer,verre,bronze" ? [] : ["ordre"], 0],
    ["matières de la basilique, vitrages seuls, sans charpente", romanMatters(BASILICA, { framing: false, glazing: true }).slice(5).join() === "verre,fer" ? [] : ["ordre"], 0],
    ["matières de l'église voûtée", ROMAN_MATTERS[VAULTED].join() === "dallage,pierre_taillee,enduit,moellon,tuile,bois,fer,verre" ? [] : ["ordre"], 0],
    ["matières de l'église voûtée, avec tour", romanMatters(VAULTED, { framing: false, doors: true, glazing: true, bells: true }).join() === "dallage,pierre_taillee,enduit,moellon,tuile,bois,fer,verre,bronze" ? [] : ["ordre"], 0],
    ["matières de l'église voûtée, sans finitions", romanMatters(VAULTED, { framing: false }).join() === "dallage,pierre_taillee,enduit,moellon,tuile" ? [] : ["ordre"], 0],
    ["église texturée", romanTextureFailures("", textured, true), 0],
    ["église texturée, verre uni", romanTextureFailures("", { ...textured, materials: [image, { ...image, name: "verre", kind: "color" }] }, true), 0],
    ["église texturée, verre avec image", romanTextureFailures("", { ...textured, materials: [{ ...image, name: "verre" }] }, true), 1],
    ["église texturée, tuile unie", romanTextureFailures("", { ...textured, materials: [{ ...image, kind: "color" }] }, true), 1],
    ["église texturée, sans UV", romanTextureFailures("", { ...textured, uvs: [] }, true), 1],
    ["église texturée, UV non finie", romanTextureFailures("", { ...textured, uvs: [NaN, 0] }, true), 1],
    ["église texturée, image illisible", romanTextureFailures("", { ...textured, materials: [{ ...image, bytes: [0, 0, 0, 0] }] }, true), 1],
    ["église en couleurs, avec image", romanTextureFailures("", { ...textured, uvs: [] }, false), 1],
    ["OBJ en couleurs", flattenedObjFailures("", "images", "newmtl a\nKd 0.5 0.4 0.3\nnewmtl b\nKd 0.2 0.4 0.3\n", ["a", "b"]), 0],
    ["OBJ blanc, sans perte déclarée", flattenedObjFailures("", undefined, "newmtl a\nKd 1 1 1\nnewmtl b\nKd 1 1 1\n", ["a", "b"]), 4],
    ["verre translucide, tuile opaque", opacityFailures("", [{ name: "verre", opacity: 0.4 }, { name: "tuile" }, { opacity: 1 }]), 0],
    ["verre sans opacité", opacityFailures("", [{ name: "verre" }]), 1],
    ["verre opaque", opacityFailures("", [{ name: "verre", opacity: 1 }]), 1],
    ["verre invisible", opacityFailures("", [{ name: "verre", opacity: 0 }]), 1],
    ["tuile translucide, couleur invisible", opacityFailures("", [{ name: "tuile", opacity: 0.4 }, { opacity: 0 }]), 2],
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
