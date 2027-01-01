// Relecture d'un 3MF écrit par cg3mf::export_bytes (src/cgmesh/mesh_io_3mf.h), avec la zlib de Node.
//
//   - archive : trois parties, dans l'ordre, tailles et CRC exacts ;
//   - objets : indices valides, chaque arête parcourue une fois dans chaque sens, volume positif, couleur et nom de sa
//     matière ; le parent, seul posé sur le plateau, les réunit sans propriété ;
//   - pièce : plus petit sommet à l'origine, dimensions et triangles annoncés, triangles du STL s'il est donné.

import zlib from "node:zlib";

const PARTS = ["[Content_Types].xml", "_rels/.rels", "3D/3dmodel.model"];

// Texte du modèle ; lève si l'archive est fausse.
function modelOf(bytes) {
  const b = Buffer.from(bytes);
  let at = 0, text;
  for (const name of PARTS) {
    if (b.readUInt32LE(at) !== 0x04034b50) throw new Error(`en-tête de ${name}`);
    const method = b.readUInt16LE(at + 8), crc = b.readUInt32LE(at + 14), packed = b.readUInt32LE(at + 18), size = b.readUInt32LE(at + 22);
    const start = at + 30 + b.readUInt16LE(at + 26);
    if (b.toString("utf8", at + 30, start) !== name) throw new Error(`${name} attendu`);
    const raw = b.subarray(start, start + packed), data = method === 8 ? zlib.inflateRawSync(raw) : raw;
    if (data.length !== size || zlib.crc32(data) !== crc) throw new Error(`taille ou CRC de ${name}`);
    text = data;
    at = start + packed;
  }
  if (b.readUInt32LE(at) !== 0x02014b50) throw new Error("répertoire central attendu");
  return text.toString("utf8");
}

// Un triangle par ses trois sommets, le plus petit d'abord.
function keyOf(p) {
  const s = p.map((q) => q.map((x) => Math.fround(x) + 0).join());
  const i = s[0] <= s[1] && s[0] <= s[2] ? 0 : s[1] <= s[2] ? 1 : 2;
  return `${s[i]} ${s[(i + 1) % 3]} ${s[(i + 2) % 3]}`;
}

// `expected` : { triangles, extentMm, matters }, tels que exportPrint les annonce. `stl` : octets du STL de la même pièce, ou rien.
export function threeMfFailures(label, bytes, expected, stl) {
  let xml;
  try { xml = modelOf(bytes); } catch (e) { return [`${label} : ${e.message}`]; }
  const failures = [], fail = (text) => failures.push(`${label} : ${text}`);
  if (!xml.includes('<model unit="millimeter" ')) fail("unité");
  const colors = [...xml.matchAll(/<base name="([^"]*)" displaycolor="(#[0-9A-F]{6}(?:[0-9A-F]{2})?)"\/>/g)].map((m) => m[1]);
  const objects = [...xml.matchAll(/<object id="(\d+)" type="model" name="([^"]*)"( pid="1" pindex="(\d+)")?>([\s\S]*?)<\/object>/g)];
  const meshes = objects.filter((o) => o[5].startsWith("<mesh>")), parents = objects.filter((o) => o[5].startsWith("<components>"));
  const items = [...xml.matchAll(/<item objectid="(\d+)" transform="1 0 0 0 1 0 0 0 1 (\S+) (\S+) (\S+)"\/>/g)];
  if (items.length !== 1) return [...failures, `${label} : ${items.length} pièces sur le plateau`];
  const joined = parents.map((o) => [...o[5].matchAll(/<component objectid="(\d+)"\/>/g)].map((m) => m[1]).join()).join();
  if (parents.length !== (meshes.length > 1 ? 1 : 0) || parents.some((o) => o[3]) || (parents.length && joined !== meshes.map((o) => o[1]).join()))
    fail("objet parent");
  if (items[0][1] !== (parents[0] ?? meshes[0])[1]) fail("objet posé");

  const lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity], keys = new Map();
  const perColor = colors.map(() => 0);
  let triangles = 0;
  for (const [, , name, , pindex, mesh] of meshes) {
    if (colors[pindex] !== name) fail(`objet ${name} de couleur ${colors[pindex]}`);
    const points = [...mesh.matchAll(/<vertex x="([^"]+)" y="([^"]+)" z="([^"]+)"\/>/g)].map((m) => [+m[1], +m[2], +m[3]]);
    for (const p of points) p.forEach((x, k) => { lo[k] = Math.min(lo[k], x); hi[k] = Math.max(hi[k], x); });
    const edges = new Map();
    let count = 0, bad = 0, volume = 0;
    for (const m of mesh.matchAll(/<triangle v1="(\d+)" v2="(\d+)" v3="(\d+)"(?: pid="1" p1="(\d+)")?\/>/g)) {
      const t = [+m[1], +m[2], +m[3]], color = +(m[4] ?? pindex);
      count++;
      perColor[color]++;
      if (t.some((i) => !(i < points.length)) || new Set(t).size !== 3) { bad++; continue; }
      const [a, b, c] = t.map((i) => points[i]);
      volume += a[0] * (b[1] * c[2] - b[2] * c[1]) + a[1] * (b[2] * c[0] - b[0] * c[2]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
      for (let i = 0; i < 3; i++) { const e = t[i] * points.length + t[(i + 1) % 3]; edges.set(e, (edges.get(e) ?? 0) + 1); }
      if (stl) { const k = keyOf([a, b, c]); keys.set(k, (keys.get(k) ?? 0) + 1); }
    }
    if (mesh.split("<triangle ").length - 1 !== count) fail(`objet ${name} : triangle mal écrit`);
    for (const [e, n] of edges) if (n !== 1 || edges.get((e % points.length) * points.length + Math.floor(e / points.length)) !== 1) bad++;
    if (bad) fail(`objet ${name} : ${bad} triangles faux ou arêtes ouvertes`);
    if (!(volume > 0)) fail(`objet ${name} : faces vers l'intérieur`);
    const matter = expected.matters?.find((m) => m.label === name);
    if (matter?.objectTriangles !== count) fail(`objet ${name} : ${count} triangles, ${matter?.objectTriangles} annoncés`);
    triangles += count;
  }
  if (triangles !== expected.triangles) fail(`${triangles} triangles, ${expected.triangles} annoncés`);
  if (expected.matters?.map((m) => `${m.label} ${m.triangles}`).join() !== colors.map((c, i) => `${c} ${perColor[i]}`).join()) fail("matières autres que celles annoncées");
  for (let k = 0; k < 3; k++) {
    if (Math.fround(lo[k]) + Math.fround(items[0][2 + k]) !== 0) fail(`sommet le plus bas de l'axe ${k} hors du plateau`);
    if (!(Math.abs(hi[k] - lo[k] - expected.extentMm[k]) < 1e-3)) fail(`dimension ${k}`);
  }
  if (stl) {
    const view = new DataView(stl.buffer, stl.byteOffset);
    let missing = 0;
    for (let at = 84; at < stl.length; at += 50) {
      const k = keyOf([1, 2, 3].map((i) => [0, 1, 2].map((j) => view.getFloat32(at + 12 * i + 4 * j, true))));
      if (keys.get(k)) keys.set(k, keys.get(k) - 1); else missing++;
    }
    if (missing) fail(`${missing} triangles du STL absents`);
  }
  return failures;
}
