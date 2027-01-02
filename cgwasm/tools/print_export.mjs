// Contrôle de l'export pour l'impression 3D des édifices romans (binding exportPrint).
//
//   - STL : taille du fichier, nombre de triangles, dimensions annoncées, toute arête parcourue
//     autant de fois dans un sens que dans l'autre (surface fermée et orientée), volume signé
//     positif (faces vers l'extérieur), normales écrites conformes à l'ordre des sommets ;
//   - relief : plus de triangles que sans, mêmes dimensions ; échelle : dimensions au 1/N ;
//     détail minimal : plus fin, plus de triangles ;
//   - aucun, tuiles, pierres, tout : la réponse rend la valeur appliquée, « tout » a les triangles
//     des tuiles et ceux des pierres, les cotes des pierres suivent l'échelle et le détail ;
//   - booléen à la place du mot, comme le donne une page d'une autre version : refus qui le dit, jamais un fichier ;
//   - GLB : vraie grandeur, en mètres une fois lu, triangles du STL, matériaux et images du GLB
//     ordinaire ;
//   - 3MF : three_mf.mjs, triangles du STL, une matière par couleur ; sans matières, un seul objet ;
//   - refus : motif, aucun octet, aucune exception ;
//   - exports ordinaires et maillage affiché inchangés après un export, mémoire rendue.
//
// Chaque détecteur est appliqué à un fichier altéré, qu'il doit refuser.

import { threeMfFailures } from "./three_mf.mjs";

const REFUSALS = [
  // [libellé, format, relief, échelle, détail, motif attendu]
  ["échelle nulle", "stl", "tuiles", 0, 0.2, /1000/],
  ["échelle nulle sans relief", "stl", "aucun", 0, 0.2, /1000/],
  ["échelle non numérique", "glb", "tuiles", NaN, 0.2, /1000/],
  ["échelle trop grande", "stl", "tuiles", 1001, 0.2, /1000/],
  ["détail nul", "stl", "tuiles", 100, 0, /detail/],
  ["détail non numérique", "stl", "tuiles", 100, NaN, /detail/],
  ["détail plus large qu'une tuile", "stl", "tuiles", 1000, 0.2, /detail/],
  ["échelle nulle, pierres", "stl", "pierres", 0, 0.2, /1000/],
  ["détail nul, pierres", "stl", "pierres", 100, 0, /pierres.*detail/],
  ["joints de plus de 40 mm", "stl", "pierres", 100, 0.401, /^Relief des pierres : .*tiers des murs/],
  ["joints de plus de 40 mm, avec les tuiles", "glb", "tout", 300, 0.2, /^Relief des pierres : .*tiers des murs/],
  ["échelle nulle, 3MF", "3mf", "tuiles", 0, 0.2, /1000/],
  ["joints de plus de 40 mm, 3MF", "3mf", "tout", 300, 0.2, /^Relief des pierres : .*tiers des murs/],
  ["format inconnu", "ply", "tuiles", 100, 0.2, /format/],
  ["relief inconnu", "stl", "briques", 100, 0.2, /relief inconnu : « briques »/],
  ["relief vide", "stl", "", 100, 0.2, /relief inconnu/],
  ["relief en capitales", "glb", "Tout", 100, 0.2, /relief inconnu/],
];

// Défauts d'un STL binaire, dimensions attendues en mm.
export function stlFailures(label, bytes, triangles, extentMm) {
  const n = bytes.length >= 84 ? new DataView(bytes.buffer, bytes.byteOffset).getUint32(80, true) : -1;
  if (n < 1 || n !== triangles || bytes.length !== 84 + 50 * n)
    return [`${label} : ${bytes.length} octets, ${n} triangles écrits, ${triangles} annoncés`];
  const view = new DataView(bytes.buffer, bytes.byteOffset);
  const failures = [], lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity];
  const ids = new Map(), edges = new Map(), stride = 3 * n;
  let volume = 0, turned = 0;
  for (let t = 0; t < n; t++) {
    const point = (i) => [0, 1, 2].map((k) => view.getFloat32(84 + 50 * t + 12 * i + 4 * k, true));
    const normal = point(0), p = [point(1), point(2), point(3)];
    const cross = (u, v) => [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]];
    const dot = (u, v) => u[0] * v[0] + u[1] * v[1] + u[2] * v[2];
    const minus = (u, v) => u.map((x, k) => x - v[k]);
    const area = cross(minus(p[1], p[0]), minus(p[2], p[0])), size = Math.hypot(...area);
    if (size > 1e-6 && !(dot(normal, area) > 0.99 * size)) turned++;
    volume += dot(p[0], cross(p[1], p[2])) / 6;
    const corner = p.map((p) => {
      p.forEach((x, k) => { lo[k] = Math.min(lo[k], x); hi[k] = Math.max(hi[k], x); });
      const key = p.map((x) => x + 0).join();
      if (!ids.has(key)) ids.set(key, ids.size);
      return ids.get(key);
    });
    for (let i = 0; i < 3; i++) {
      const a = corner[i], b = corner[(i + 1) % 3];
      const key = Math.min(a, b) * stride + Math.max(a, b);
      edges.set(key, (edges.get(key) ?? 0) + (a < b ? 1 : -1));
    }
  }
  const open = [...edges.values()].filter((c) => c !== 0).length;
  if (open) failures.push(`${label} : ${open} arêtes ouvertes`);
  if (!(volume > 0)) failures.push(`${label} : volume signé de ${volume} mm3, faces vers l'intérieur`);
  if (turned) failures.push(`${label} : ${turned} normales contraires à l'ordre des sommets`);
  const extent = hi.map((x, k) => x - lo[k]);
  if (extentMm.length !== 3 || extent.some((x, k) => !(Math.abs(x - extentMm[k]) < 1e-3)))
    failures.push(`${label} : dimensions ${extent}, annoncées ${extentMm}`);
  return failures;
}

// Contenu d'un GLB lu : dimensions en mètres, triangles, matériaux employés et leurs images.
function readGlb(bytes) {
  const b = Buffer.from(bytes);
  if (b.length < 20 || b.toString("latin1", 0, 4) !== "glTF") return null;
  const g = JSON.parse(b.toString("utf8", 20, 20 + b.readUInt32LE(12)));
  const primitives = g.meshes[0].primitives;
  const boxes = primitives.map((p) => g.accessors[p.attributes.POSITION]);
  const matter = (p) => {
    const m = g.materials?.[p.material], texture = m?.pbrMetallicRoughness?.baseColorTexture;
    const image = texture && g.images?.[g.textures?.[texture.index]?.source];
    const size = (image && g.bufferViews[image.bufferView]?.byteLength) || 0;
    return `${m?.name}:${size}${texture && p.attributes.TEXCOORD_0 === undefined ? ":sans UV" : ""}`;
  };
  return {
    extent: [0, 1, 2].map((k) =>
      (Math.max(...boxes.map((a) => a.max[k])) - Math.min(...boxes.map((a) => a.min[k]))) * g.nodes[0].scale[k]),
    triangles: primitives.reduce((n, p) => n + g.accessors[p.indices].count / 3, 0),
    matters: [...new Set(primitives.map(matter))].sort(),
  };
}

const same = (a, b) => Buffer.compare(Buffer.from(a), Buffer.from(b)) === 0;

function ordinary(Module, id) {
  const obj = Module.exportObj(id, "x").bytes.slice(), glb = Module.exportGlb(id, "x").bytes.slice();
  const d = Module.meshData(id);
  const floats = (a) => new Uint8Array(a.slice().buffer);
  return [obj, glb, floats(d.positions), floats(d.indices)];
}

export function printExportFailures(Module, name, tooWideApse) {
  if (typeof Module.exportPrint !== "function") return [`${name} : binding exportPrint absent du module`];
  const failures = [], id = Module.createShape(name), dressed = name === "Romanesque Provencal Church";   // murs de pierre taillée
  Module.setParam(id, "Materials", 2);
  const print = (...args) => {
    try { return Module.exportPrint(id, "piece", ...args); } catch (e) { return { thrown: String(e), bytes: [], triangles: 0, extentMm: [] }; }
  };
  const refusal = (label, r, motif) => {
    if (r.thrown || r.refused === undefined || !motif.test(r.refused) || r.bytes.length !== 0 || r.triangles !== 0)
      failures.push(`${name}, ${label} : refus attendu, reçu ${r.thrown ?? r.refused ?? `${r.bytes.length} octets`}`);
  };

  const before = ordinary(Module, id);
  print("ply", "aucun", 100, 0.2);   // rend le tampon de l'export ordinaire, compté sinon dans la mémoire de départ
  // Le premier relief de pierres lit leur table, gardée ensuite : il précède la mesure.
  print("stl", "pierres", 100, 0.2);
  const used = Module.heapUsedBytes();
  const tiled = print("stl", "tuiles", 100, 0.2), bare = print("stl", "aucun", 100, 0.2), half = print("stl", "aucun", 200, 0.2);
  const glb = print("glb", "tuiles", 100, 0.2), coarse = print("stl", "tuiles", 100, 0.4);
  const stony = print("stl", "pierres", 100, 0.2), both = print("stl", "tout", 100, 0.2), bothGlb = print("glb", "tout", 100, 0.2);
  const thin = print("stl", "pierres", 200, 0.2), wide = print("stl", "pierres", 50, 0.2);
  for (const [label, relief, r] of [["relief", "tuiles", tiled], ["détail de 0,4", "tuiles", coarse], ["sans relief", "aucun", bare], ["1/200", "aucun", half], ["GLB", "tuiles", glb],
    ["pierres", "pierres", stony], ["tout", "tout", both], ["GLB, tout", "tout", bothGlb], ["pierres au 1/200", "pierres", thin], ["pierres au 1/50", "pierres", wide]])
    if (r.thrown || r.refused !== undefined) failures.push(`${name}, ${label} : ${r.thrown ?? r.refused}`);
    else if (r.relief !== relief) failures.push(`${name}, ${label} : relief appliqué « ${r.relief} », demandé « ${relief} »`);
  if (failures.length) { Module.destroyShape(id); return failures; }

  failures.push(...stlFailures(`${name}, STL`, tiled.bytes, tiled.triangles, tiled.extentMm));
  failures.push(...stlFailures(`${name}, STL sans relief`, bare.bytes, bare.triangles, bare.extentMm));
  failures.push(...stlFailures(`${name}, STL pierres`, stony.bytes, stony.triangles, stony.extentMm));
  failures.push(...stlFailures(`${name}, STL tout`, both.bytes, both.triangles, both.extentMm));
  if (bare.triangles !== before[3].length / 12) failures.push(`${name} : sans relief, ${bare.triangles} triangles, autres que ceux affichés`);
  if (!(tiled.triangles > 2 * bare.triangles)) failures.push(`${name} : relief sans effet, ${tiled.triangles} triangles`);
  if (!(tiled.triangles > coarse.triangles && coarse.triangles > bare.triangles))
    failures.push(`${name} : détail minimal sans effet, ${tiled.triangles} triangles à 0,2 mm et ${coarse.triangles} à 0,4`);
  const ofTiles = tiled.triangles - bare.triangles, ofStones = stony.triangles - bare.triangles, ofBoth = both.triangles - bare.triangles;
  if (!(ofStones > 2 * bare.triangles)) failures.push(`${name} : pierres sans effet, ${stony.triangles} triangles`);
  // Les tuiles cachent quelques pierres de plus ou de moins au bord des toits.
  if (!(Math.abs(ofBoth - ofTiles - ofStones) < 0.01 * ofStones))
    failures.push(`${name} : « tout » ajoute ${ofBoth} triangles, les tuiles ${ofTiles} et les pierres ${ofStones}`);
  if (tiled.stones !== undefined || bare.stones !== undefined) failures.push(`${name} : cotes de pierres sans pierres`);
  const near = (x, y) => Math.abs(x - y) < 1e-9;
  for (const [label, r, relief, bounded, joint, widened] of [["1/100", stony, 0.21, false, 0.2, true], ["tout", both, 0.21, false, 0.2, true],
    ["1/200", thin, 0.155, true, 0.2, true], ["1/50", wide, 0.32, false, dressed ? 0.2 : 0.36, dressed]]) {
    const s = r.stones;
    if (!(s?.count > 1000 && near(s.reliefMm, relief) && s.reliefBounded === bounded && near(s.jointMm, joint) && s.dressed === dressed && s.jointWidened === widened))
      failures.push(`${name}, pierres, ${label} : cotes ${JSON.stringify(s)}`);
  }
  const all = readGlb(bothGlb.bytes);
  if (bothGlb.triangles !== both.triangles || all?.triangles !== both.triangles) failures.push(`${name} : GLB « tout » de ${all?.triangles} triangles, STL de ${both.triangles}`);
  const read = readGlb(glb.bytes), shown = readGlb(before[1]), metres = read?.extent;
  if (glb.triangles !== tiled.triangles || read?.triangles !== tiled.triangles)
    failures.push(`${name} : GLB de ${read?.triangles} triangles, ${glb.triangles} annoncés, STL de ${tiled.triangles}`);
  if (!shown.matters.some((m) => /^tuile:[1-9]/.test(m))) failures.push(`${name} : GLB ordinaire sans image de tuile, comparaison sans objet`);
  if (read?.matters.join() !== shown.matters.join())
    failures.push(`${name} : matières du GLB « ${read?.matters} », affichées « ${shown.matters} »`);
  if (all?.matters.join() !== shown.matters.join()) failures.push(`${name} : matières du GLB « tout » « ${all?.matters} », affichées « ${shown.matters} »`);
  for (let k = 0; k < 3; k++) {
    if (!(Math.abs(both.extentMm[k] - bare.extentMm[k]) < 1e-2 && Math.abs(stony.extentMm[k] - bare.extentMm[k]) < 1e-2)) failures.push(`${name} : les pierres changent la dimension ${k}`);
    if (!(Math.abs(tiled.extentMm[k] - bare.extentMm[k]) < 1e-2)) failures.push(`${name} : le relief change la dimension ${k}`);
    if (!(Math.abs(2 * half.extentMm[k] - bare.extentMm[k]) < 1e-2)) failures.push(`${name} : dimension ${k} au 1/200`);
    if (!metres || !(Math.abs(metres[k] * 10 - tiled.extentMm[k]) < 1e-2)) failures.push(`${name}, GLB : dimension ${k} de ${metres?.[k]} m`);
  }

  const packed = print("3mf", "tout", 100, 0.2), plainPacked = print("3mf", "aucun", 100, 0.2);
  for (const [label, r, stl, soup] of [["3MF tout", packed, both, null], ["3MF sans relief", plainPacked, bare, bare.bytes]]) {
    if (r.thrown || r.refused !== undefined) { failures.push(`${name}, ${label} : ${r.thrown ?? r.refused}`); continue; }
    if (r.triangles !== stl.triangles || r.extentMm.join() !== stl.extentMm.join()) failures.push(`${name}, ${label} : autre pièce que le STL`);
    failures.push(...threeMfFailures(`${name}, ${label}`, r.bytes, r, soup));
    if (!(r.bytes.length < stl.bytes.length / 5)) failures.push(`${name}, ${label} : ${r.bytes.length} octets, mal comprimé`);
    // Matières du GLB, une couleur chacune.
    const names = r.matters.map((m) => m.name).sort().join();
    if (names !== shown.matters.map((m) => m.split(":")[0]).sort().join()) failures.push(`${name}, ${label} : matières ${names}`);
  }
  if (both.matters !== undefined || bothGlb.matters !== undefined) failures.push(`${name} : matières annoncées hors du 3MF`);
  Module.setParam(id, "Materials", 1);
  const grey = print("3mf", "aucun", 100, 0.2);
  if (grey.matters?.length !== 1 || grey.matters[0].name !== "") failures.push(`${name}, 3MF sans matières : ${JSON.stringify(grey.matters)}`);
  else failures.push(...threeMfFailures(`${name}, 3MF sans matières`, grey.bytes, grey, null));
  Module.setParam(id, "Materials", 2);

  // Fichiers altérés : un triangle de moins, une dimension fausse, l'ordre des sommets ou une normale inversés.
  const cut = tiled.bytes.slice(0, tiled.bytes.length - 50);
  new DataView(cut.buffer).setUint32(80, tiled.triangles - 1, true);
  if (stlFailures("", cut, tiled.triangles - 1, tiled.extentMm).length === 0) failures.push(`${name} : STL ouvert non détecté`);
  if (stlFailures("", bare.bytes, bare.triangles, tiled.extentMm.map((x) => x * 1.01)).length === 0) failures.push(`${name} : dimension fausse non détectée`);

  const altered = (change) => {
    const bytes = bare.bytes.slice(), view = new DataView(bytes.buffer);
    for (let o = 84; o < bytes.length; o += 50) change(bytes, view, o);
    return stlFailures("", bytes, bare.triangles, bare.extentMm).join();
  };
  const flipped = altered((bytes, view, o) => {
    const p = bytes.slice(o + 12, o + 24);
    bytes.copyWithin(o + 12, o + 24, o + 36);
    bytes.set(p, o + 24);
    for (let k = 0; k < 12; k += 4) view.setFloat32(o + k, -view.getFloat32(o + k, true), true);
  });
  if (!/volume signé/.test(flipped)) failures.push(`${name} : faces retournées non détectées`);
  const negated = altered((bytes, view, o) => {
    for (let k = 0; k < 12; k += 4) view.setFloat32(o + k, -view.getFloat32(o + k, true), true);
  });
  if (!/normales contraires/.test(negated)) failures.push(`${name} : normales inversées non détectées`);

  for (const [label, format, relief, scale, detail, motif] of REFUSALS) refusal(label, print(format, relief, scale, detail), motif);
  if (print("stl", "briques", 100, 0.2).relief !== undefined) failures.push(`${name} : relief inconnu rendu comme appliqué`);
  if (print("stl", "pierres", 300, 0.2).relief !== "pierres") failures.push(`${name} : refus sans le relief demandé`);
  for (const old of [true, false]) {
    const r = print("stl", old, 100, 0.2);
    refusal(`relief booléen ${old}`, r, /pas de la même version/);
    if (r.relief !== undefined) failures.push(`${name} : relief booléen ${old} rendu comme appliqué`);
  }

  const kept = Module.heapUsedBytes() - used;
  if (kept > 1e4) failures.push(`${name} : ${kept} octets gardés après les exports`);
  const after = ordinary(Module, id);
  before.forEach((b, i) => { if (!same(b, after[i])) failures.push(`${name} : ${["OBJ", "GLB", "sommets", "faces"][i]} changé par l'export`); });

  Module.setParam(id, "Apse diameter", tooWideApse);
  Module.meshData(id);
  const error = Module.shapeError(id);
  if (error === "") failures.push(`${name} : abside trop large acceptée`);
  refusal("abside trop large", print("stl", "tout", 100, 0.2), /contrainte/);
  if (Module.shapeError(id) !== error) failures.push(`${name} : erreur de la forme changée par l'export`);
  Module.destroyShape(id);
  refusal("forme détruite", print("stl", "tuiles", 100, 0.2), /forme/);
  return failures;
}

// Église gothique : pièce imprimée au 1/100 et au 1/200, relue ; ce que l'export retire ou épaissit est annoncé, et les
// exports ordinaires gardent le modèle affiché. Un voûtain épaissi qui ne tient plus sous le triforium est refusé avec sa cause.
export function gothicPrintFailures(Module, name) {
  const failures = [], id = Module.createShape(name);
  for (const [key, value] of [["Materials", 2], ["Glazing", 0], ["Bays", 3]]) if (!Module.setParam(id, key, value)) failures.push(`${name} : réglage absent, ${key}`);
  const print = (format, relief, scale) => {
    try { return Module.exportPrint(id, "piece", format, relief, scale, 0.2); } catch (e) { return { thrown: String(e), bytes: [], triangles: 0, extentMm: [] }; }
  };
  const before = ordinary(Module, id), shown = readGlb(before[1]);
  const named = (matters) => matters.map((m) => m.split(":")[0]).sort().join();
  if (named(shown.matters) !== "ardoise,bois,dallage,enduit,fer,moellon,pierre_taillee,verre") failures.push(`${name} : matières affichées ${named(shown.matters)}`);
  const STONES = "ardoise,dallage,enduit,moellon,pierre_taillee", extents = {};
  for (const [scale, matters, notes] of [
    [100, STONES, [/^vitrages et barlotieres retires/, /^charpente retiree a toute echelle/]],
    [200, STONES, [/^vitrages et barlotieres retires/, /^charpente retiree a toute echelle/, /^voutains epaissis de 0\.12 a 0\.16 m/,
      /^toit de la nef epaissi par-dessous de 0\.132 a 0\.16 m/, /^voutains de 0\.\d+ mm au plus mince/]],
  ]) {
    const label = `${name}, 1/${scale}`, stl = print("stl", "aucun", scale), glb = print("glb", "aucun", scale), packed = print("3mf", "aucun", scale);
    const bad = [stl, glb, packed].map((r) => r.thrown ?? r.refused).filter((r) => r !== undefined);
    if (bad.length) { failures.push(`${label} : ${bad.join(" ; ")}`); continue; }
    failures.push(...stlFailures(`${label}, STL`, stl.bytes, stl.triangles, stl.extentMm));
    failures.push(...threeMfFailures(`${label}, 3MF`, packed.bytes, packed, stl.bytes));
    const read = readGlb(glb.bytes);
    if (named(read.matters) !== matters) failures.push(`${label}, GLB : matières ${named(read.matters)}`);
    if (packed.matters.map((m) => m.name).sort().join() !== matters) failures.push(`${label}, 3MF : matières ${packed.matters.map((m) => m.name)}`);
    if (read.triangles !== stl.triangles || packed.triangles !== stl.triangles) failures.push(`${label} : ${stl.triangles}, ${read.triangles} et ${packed.triangles} triangles`);
    if (read.extent.some((x, k) => !(Math.abs((x * 1000) / scale - stl.extentMm[k]) < 1e-2))) failures.push(`${label}, GLB : ${read.extent} m`);
    for (const r of [stl, glb, packed])
      if (r.notes?.length !== notes.length || notes.some((n, i) => !n.test(r.notes[i]))) failures.push(`${label} : écarts annoncés ${JSON.stringify(r.notes)}`);
    extents[scale] = stl.extentMm;
  }
  if (extents[100] && extents[200] && extents[100].some((x, k) => !(Math.abs(x - 2 * extents[200][k]) < 1e-2))) failures.push(`${name} : dimensions au 1/200`);
  Module.setParam(id, "Glazing", 1);
  Module.setParam(id, "Roof framing", 1);
  if (print("stl", "aucun", 100).notes !== undefined) failures.push(`${name} : écart annoncé sans raison au 1/100`);
  Module.setParam(id, "Glazing", 0);
  Module.setParam(id, "Roof framing", 0);
  for (const relief of ["tuiles", "pierres", "tout"]) {
    const r = print("stl", relief, 100);
    if (r.refused === undefined || r.bytes.length !== 0) failures.push(`${name} : relief « ${relief} » accepté`);
  }
  Module.meshData(id);
  ordinary(Module, id).forEach((b, i) => { if (!same(b, before[i])) failures.push(`${name} : ${["OBJ", "GLB", "sommets", "faces"][i]} changé par l'export`); });

  Module.setParam(id, "Web thickness", 0.1);
  Module.setParam(id, "Triforium floor level", 0.4715);
  const tight = print("stl", "aucun", 200);
  if (Module.meshData(id).nf === 0 || !/contrainte \(triforium\).*une fois les voutains epaissis de 0\.1 a 0\.16 m/.test(tight.refused ?? "") || tight.bytes.length !== 0)
    failures.push(`${name} : voûtain épaissi trop haut, reçu ${tight.refused ?? `${tight.bytes.length} octets`}`);
  Module.setParam(id, "Triforium floor level", 0.45);
  const empty = Module.meshData(id).nf, error = Module.shapeError(id);
  if (empty !== 0 || !error.startsWith("contrainte (triforium)")) failures.push(`${name} : refus attendu, ${empty} faces, « ${error} »`);
  if (!/contrainte \(triforium\)/.test(print("3mf", "aucun", 100).refused ?? "")) failures.push(`${name} : export d'un modèle refusé`);
  Module.destroyShape(id);
  return failures;
}

// Petite église gothique : tuiles en relief ou non, au 1/100 et au 1/200, relues ; vitrages et charpente retirés et annoncés ; pierres
// refusées ; les exports ordinaires gardent le modèle affiché.
export function smallChurchPrintFailures(Module, name) {
  const failures = [], id = Module.createShape(name);
  for (const [key, value] of [["Materials", 2], ["Glazing", 0], ["Bays", 2]]) if (!Module.setParam(id, key, value)) failures.push(`${name} : réglage absent, ${key}`);
  const print = (format, relief, scale) => {
    try { return Module.exportPrint(id, "piece", format, relief, scale, 0.2); } catch (e) { return { thrown: String(e), bytes: [], triangles: 0, extentMm: [] }; }
  };
  const before = ordinary(Module, id), named = (matters) => matters.map((m) => m.split(":")[0]).sort().join();
  if (named(readGlb(before[1]).matters) !== "bois,dallage,enduit,fer,moellon,pierre_taillee,tuile,verre") failures.push(`${name} : matières affichées ${named(readGlb(before[1]).matters)}`);
  const PRINTED = "bois,dallage,enduit,fer,moellon,pierre_taillee,tuile", NOTES = ["vitrages omis", "charpente omise"];   // bois et fer : les vantaux
  const sizes = {};
  for (const scale of [100, 200]) for (const relief of ["aucun", "tuiles"]) {
    const label = `${name}, 1/${scale}, ${relief}`, stl = print("stl", relief, scale), glb = print("glb", relief, scale), packed = print("3mf", relief, scale);
    const bad = [stl, glb, packed].map((r) => r.thrown ?? r.refused).filter((r) => r !== undefined);
    if (bad.length) { failures.push(`${label} : ${bad.join(" ; ")}`); continue; }
    failures.push(...stlFailures(`${label}, STL`, stl.bytes, stl.triangles, stl.extentMm));
    failures.push(...threeMfFailures(`${label}, 3MF`, packed.bytes, packed, stl.bytes));
    const read = readGlb(glb.bytes);
    if (named(read.matters) !== PRINTED) failures.push(`${label}, GLB : matières ${named(read.matters)}`);
    if (packed.matters.map((m) => m.name).sort().join() !== PRINTED) failures.push(`${label}, 3MF : matières ${packed.matters.map((m) => m.name)}`);
    if (read.triangles !== stl.triangles || packed.triangles !== stl.triangles) failures.push(`${label} : ${stl.triangles}, ${read.triangles} et ${packed.triangles} triangles`);
    if (read.extent.some((x, k) => !(Math.abs((x * 1000) / scale - stl.extentMm[k]) < 1e-2))) failures.push(`${label}, GLB : ${read.extent} m`);
    for (const r of [stl, glb, packed]) if (r.notes?.join() !== NOTES.join()) failures.push(`${label} : écarts annoncés ${JSON.stringify(r.notes)}`);
    sizes[`${relief}${scale}`] = stl;
  }
  if (!(sizes.tuiles100?.triangles > 1.5 * sizes.aucun100?.triangles)) failures.push(`${name} : tuiles sans effet, ${sizes.tuiles100?.triangles} triangles pour ${sizes.aucun100?.triangles}`);
  if (sizes.aucun200?.extentMm.some((x, k) => !(Math.abs(2 * x - sizes.aucun100?.extentMm[k]) < 1e-2))) failures.push(`${name} : dimensions au 1/200`);
  for (const relief of ["pierres", "tout"]) {
    const r = print("stl", relief, 100);
    if (!/^Relief des pierres : non pose sur les murs gothiques/.test(r.refused ?? "") || r.bytes.length !== 0) failures.push(`${name} : relief « ${relief} », reçu ${r.refused}`);
  }
  Module.setParam(id, "Glazing", 1);
  Module.setParam(id, "Roof framing", 1);
  if (print("stl", "aucun", 100).notes !== undefined) failures.push(`${name} : écart annoncé sans raison`);
  Module.setParam(id, "Glazing", 0);
  Module.setParam(id, "Roof framing", 0);
  Module.meshData(id);
  ordinary(Module, id).forEach((b, i) => { if (!same(b, before[i])) failures.push(`${name} : ${["OBJ", "GLB", "sommets", "faces"][i]} changé par l'export`); });
  Module.setParam(id, "Vault crown", 10);
  if (!/contrainte \(hauteur\)/.test(print("3mf", "aucun", 100).refused ?? "")) failures.push(`${name} : export d'un modèle refusé`);
  Module.destroyShape(id);
  return failures;
}

// STL en relief complet de la forme réglée par `settings` : même forme que sur la page, fermé, relief appliqué.
export function printedVariantFailures(Module, name, settings) {
  if (typeof Module.exportPrint !== "function") return [`${name} : binding exportPrint absent du module`];
  const id = Module.createShape(name), label = `${name}, ${JSON.stringify(settings)}, STL tout`, failures = [];
  for (const [key, value] of Object.entries(settings)) if (!Module.setParam(id, key, value)) failures.push(`${label} : réglage absent, ${key}`);
  const shown = Module.meshData(id).nf, r = Module.exportPrint(id, "piece", "stl", "tout", 100, 0.2);
  if (r.refused !== undefined) failures.push(`${label} : ${r.refused}`);
  else {
    failures.push(...stlFailures(label, r.bytes, r.triangles, r.extentMm));
    if (!(shown > 0 && r.relief === "tout" && r.triangles > 2 * shown)) failures.push(`${label} : ${r.triangles} triangles, ${shown} affichés, relief « ${r.relief} »`);
  }
  Module.destroyShape(id);
  return failures;
}

// Forme sans export pour l'impression.
export function unprintableFailures(Module, name) {
  if (typeof Module.exportPrint !== "function") return [`${name} : binding exportPrint absent du module`];
  const id = Module.createShape(name);
  const r = Module.exportPrint(id, "x", "stl", "tout", 100, 0.2);
  Module.destroyShape(id);
  return r.refused === undefined || r.bytes.length !== 0 ? [`${name} : export pour l'impression non refusé`] : [];
}
