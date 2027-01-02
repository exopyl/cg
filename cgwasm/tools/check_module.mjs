// Vérification du module maker (maker.js + maker.wasm) sous Node.
//
// Usage : node cgwasm/tools/check_module.mjs <répertoire de maker.js> <nb formes> <nb gothiques>
//
// Contrôles, tous requis pour un code de sortie 0 :
//   - le module se charge et s'instancie ;
//   - listShapes("") rend exactement <nb formes> noms, distincts ;
//   - listShapes("gothic") rend exactement <nb gothiques> noms, tous présents dans le catalogue ;
//   - chaque forme du catalogue se crée et rend un maillage non vide (nv > 0, nf > 0) ;
//   - chaque entrée de getParams porte un `id` chaîne non vide, distinct dans sa
//     forme (paramIdFailures, param_ids.mjs) ;
//   - meshDataCreased rend les triangles de meshData, et des groupes de matériau
//     contigus et complets s'il y en a (material_groups.mjs) ; pour l'église, six
//     matières nommées, aucune à `Materials` = `No`, avec chacun des clochers, avec et sans décor, UV et
//     images à `Textured` seulement, et OBJ en couleurs unies avec perte déclarée ;
//     de même pour la basilique, avec le refus d'une abside plus large que la nef ;
//     pour l'église gothique, avec et sans vitrages ni charpente ;
//     de même pour l'église voûtée, avec et sans tour, et ses finitions, avec l'effet de chaque réglage sur le maillage,
//     des refus nommés et le retour aux défauts ;
//     pour la tholos (types, toitures, piédestaux) et le temple grec (trois
//     monuments sans intérieur), aucune par défaut, celles attendues à `Yes`,
//     sur les triangles du modèle uni ;
//   - l'opacité transmise, à chaque lecture de meshDataCreased et par le graphe
//     (graphMeshView) : le verre entre 0 et 1 exclus, toute autre matière opaque, dont
//     les couleurs d'un SVG à remplissage à demi transparent ou absent ;
//   - l'export pour l'impression 3D de l'église, de la basilique et de l'église voûtée : STL fermé, dimensions, refus,
//     exports ordinaires inchangés (print_export.mjs) ; de l'église gothique : STL, GLB et 3MF relus, écarts annoncés ;
//   - le module n'écrit aucune ligne sur stderr pendant ces opérations ;
//   - le détecteur de stderr est lui-même vu fonctionner (contrôle positif).
//
// Les deux nombres attendus sont des arguments OBLIGATOIRES : un défaut égal au
// nombre observé rendrait le contrôle de cardinalité incapable d'échouer.
//
// Codes de sortie : 0 succès, 1 contrôle en échec ou module inutilisable, 2 usage.
// Le rapport JSON va sur stdout ; les diagnostics du harnais vont sur
// process.stderr, jamais par console.error, que le harnais intercepte.

import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import path from "node:path";
import { inflateRawSync } from "node:zlib";
import {
  BASILICA, CHURCH, GOTHIC_CHURCH, GOTHIC_SMALL_CHURCH, gothicMatters, smallChurchMatters, PROVENCE, ROMAN_MATTERS, romanMatters, romanMatterFailures, romanTextureFailures, sanctuaryOf, flattenedObjFailures, materialGroupFailures, opacityFailures, TEMPLE, TEMPLE_MATTERS, templeMatterFailures,
  THOLOS, tholosMatterFailures, tholosMatters, VAULTED,
} from "./material_groups.mjs";
import { paramIdFailures } from "./param_ids.mjs";
import { gothicPrintFailures, smallChurchPrintFailures, printExportFailures, printedVariantFailures, unprintableFailures } from "./print_export.mjs";

function usage(message) {
  process.stderr.write(`${message}\n`);
  process.stderr.write("usage : node check_module.mjs <répertoire de maker.js> <nb formes> <nb gothiques>\n");
  process.exit(2);
}

function parseCount(text, label) {
  if (text === undefined) usage(`argument manquant : ${label}`);
  if (!/^\d+$/.test(text)) usage(`${label} doit être un entier positif, reçu « ${text} »`);
  return Number(text);
}

const [webDir, totalArg, gothicArg] = process.argv.slice(2);
if (!webDir) usage("argument manquant : répertoire de maker.js");
const expectedTotal = parseCount(totalArg, "nb formes");
const expectedGothic = parseCount(gothicArg, "nb gothiques");

const fail = (message) => {
  process.stderr.write(`check_module : ${message}\n`);
  process.exit(1);
};

// Le module est construit avec -sENVIRONMENT=web,worker : il ne lit ni
// `wasmBinary` ni `printErr` passés en argument. Il lie sa sortie d'erreur à
// console.error à sa création et ne consulte que le crochet `instantiateWasm`.
// D'où l'interception de console.error AVANT l'appel à la fabrique, et
// l'instanciation à partir des octets lus ici.
const stderrLines = [];
console.error = (...args) => stderrLines.push(args.join(" "));

let Module;
try {
  const { default: createMakerModule } = await import(pathToFileURL(path.resolve(webDir, "maker.js")).href);
  const bytes = readFileSync(path.resolve(webDir, "maker.wasm"));
  Module = await new Promise((resolve, reject) => {
    createMakerModule({
      instantiateWasm(imports, done) {
        WebAssembly.instantiate(bytes, imports)
          .then((r) => done(r.instance, r.module))
          .catch(reject);
        return {};
      },
    }).then(resolve, reject);
  });
} catch (e) {
  // La sortie d'erreur du module est interceptée : la restituer, elle porte
  // souvent la cause (abort, import manquant).
  const captured = stderrLines.length ? `\nstderr du module :\n${stderrLines.join("\n")}` : "";
  fail(`chargement du module impossible : ${e && e.stack ? e.stack : e}${captured}`);
}

// Contrôle positif : une écriture sur /dev/stderr par le système de fichiers du
// module emprunte le même chemin (fd 2 -> sortie d'erreur du module) que
// std::cerr côté C++. Si elle n'est pas vue, une absence de ligne stderr plus
// bas ne prouverait rien.
const PROBE = "check_module-stderr-probe";
{
  const stream = Module.FS.open("/dev/stderr", "w");
  const payload = new TextEncoder().encode(`${PROBE}\n`);
  Module.FS.write(stream, payload, 0, payload.length);
  Module.FS.close(stream);
}
const probeDetected = stderrLines.includes(PROBE);
stderrLines.length = 0;

const all = JSON.parse(Module.listShapes("")).map((e) => e.name);
const gothic = JSON.parse(Module.listShapes("gothic")).map((e) => e.name);

const failures = [];
if (all.length !== expectedTotal) failures.push(`catalogue : ${all.length} formes, ${expectedTotal} attendues`);
if (new Set(all).size !== all.length) failures.push("catalogue : noms en double");
if (gothic.length !== expectedGothic) failures.push(`gothiques : ${gothic.length} formes, ${expectedGothic} attendues`);
for (const name of gothic) {
  if (!all.includes(name)) failures.push(`gothique absente du catalogue : ${name}`);
}

// Copies : les vues rendues par le module sont invalides à l'appel suivant.
const copy = (mesh) => ({
  ...mesh,
  positions: mesh.positions.slice(),
  indices: mesh.indices.slice(),
  ...(mesh.normals && { normals: mesh.normals.slice() }),
  ...(mesh.uvs && { uvs: mesh.uvs.slice() }),
});
let glazedModels = 0;
const checkOpacity = (label, materials) => {
  failures.push(...opacityFailures(label, materials));
  if (materials?.some((m) => m.name === "verre")) glazedModels += 1;
};
const creasedOf = (id) => {
  const creased = copy(Module.meshDataCreased(id, 22));
  Module.releaseMeshDataCreased();
  checkOpacity(`forme ${id}, opacité`, creased.materials);
  return creased;
};

const counts = {};
let groupedShapes = 0;
let paramsChecked = 0;
for (const name of all) {
  const id = Module.createShape(name);
  if (id < 0) {
    failures.push(`${name} : createShape a rendu ${id}`);
    continue;
  }
  const mesh = copy(Module.meshData(id));
  counts[name] = [mesh.nv, mesh.nf];
  if (!(mesh.nv > 0 && mesh.nf > 0)) failures.push(`${name} : maillage vide (nv=${mesh.nv}, nf=${mesh.nf})`);
  const creased = creasedOf(id);
  failures.push(...materialGroupFailures(name, mesh, creased, { ...ROMAN_MATTERS, [THOLOS]: [], [TEMPLE]: [] }[name]));
  if (creased.groups?.length > 0) groupedShapes += 1;
  const params = JSON.parse(Module.getParams(id));
  failures.push(...paramIdFailures(name, params));
  if (Array.isArray(params)) paramsChecked += params.length;
  Module.destroyShape(id);
}

// Tuiles faîtières, décor de pierre, vantaux, vitrages, cloches : chaque réglage de `DECORS[name]` ajoute des faces, seul comme avec les
// autres ; les faîtières et le décor de pierre ne changent pas les matières, les autres ajoutent les leurs. `room` : réglages qui laissent de la place à tous, une pièce sans place étant omise.
// `HIDES[key]` : réglage à retirer pour compter les faces de `key`. Sans tympan, les vantaux sont cintrés et ont plus de
// faces que sous un linteau.
const DECOR_OF_BOTH = ["Ridge tiles", "Cornices", "String courses", "Opening surrounds", "Quoins"];
const DECORS = { [CHURCH]: [...DECOR_OF_BOTH, "Portal columns", "Tympanum", "Door leaves", "Glazing", "Bells"], [BASILICA]: [...DECOR_OF_BOTH, "Door leaves", "Glazing"],
  [VAULTED]: ["Cornices", "Opening surrounds", "Door leaves", "Glazing", "Bells"], [PROVENCE]: ["Door leaves", "Glazing"] };
const OFF = { "Door leaves": 2 };   // 1 pour les autres
const HIDES = { "Tympanum": "Door leaves" };
const decorFailures = (name, id, room) => {
  const DECOR = DECORS[name];
  const found = [], before = Module.getParams(id);
  const facesWith = (shown) => {
    for (const key of DECOR) if (!Module.setParam(id, key, shown.includes(key) ? 0 : OFF[key] ?? 1)) found.push(`${name} : réglage absent, ${key}`);
    const mesh = copy(Module.meshData(id)), label = `${name}, décor : ${shown.join(", ") || "aucun"}`;
    found.push(...materialGroupFailures(label, mesh, creasedOf(id),
      romanMatters(name, { framing: name !== VAULTED && name !== PROVENCE, doors: shown.includes("Door leaves"), glazing: shown.includes("Glazing"), bells: shown.includes("Bells") })));
    return mesh.nf;
  };
  Module.setParam(id, "Materials", 0);
  for (const [key, value] of Object.entries(room)) if (!Module.setParam(id, key, value)) found.push(`${name} : réglage absent, ${key}`);
  const none = facesWith([]);
  const alone = DECOR.map((key) => facesWith([key]) - none), every = facesWith(DECOR);
  const among = DECOR.map((key) => {
    const others = DECOR.filter((k) => k !== key && k !== HIDES[key]);
    return facesWith([...others, key]) - facesWith(others);
  });
  if (![...alone, ...among].every((n) => n > 0))
    found.push(`${name} : faces sans décor ${none}, ajoutées par ${DECOR.join(", ")} ${alone.join(", ")}, parmi les autres ${among.join(", ")}, avec tout ${every}`);
  for (const p of JSON.parse(before)) if ([...DECOR, ...Object.keys(room), "Materials"].includes(p.id)) Module.setParam(id, p.id, p.value);
  return found;
};

// Réglages propres à une région : chaque valeur est admise et rend son propre maillage, et le défaut remis rend le sien.
const choicesFailures = (name, id, cases) => {
  const found = [], params = JSON.parse(Module.getParams(id)), start = copy(Module.meshData(id));
  const same = (a, b) => Buffer.compare(Buffer.from(a.positions.buffer), Buffer.from(b.positions.buffer)) === 0
    && Buffer.compare(Buffer.from(a.indices.buffer), Buffer.from(b.indices.buffer)) === 0;
  for (const [key, values, around = {}] of cases) {
    for (const [k, v] of Object.entries(around)) if (!Module.setParam(id, k, v)) found.push(`${name} : réglage absent, ${k}`);
    const seen = [];
    for (const value of values) {
      if (!Module.setParam(id, key, value)) { found.push(`${name} : réglage absent, ${key}`); break; }
      const mesh = copy(Module.meshData(id)), error = Module.shapeError(id), label = `${name}, ${key}=${value}`;
      if (error || mesh.nf === 0) found.push(`${label} : ${mesh.nf} faces, « ${error} »`);
      else if (seen.some((other) => same(other, mesh))) found.push(`${label} : maillage d'une autre valeur`);
      seen.push(mesh);
      const now = JSON.parse(Module.getParams(id));
      if (now.find((p) => p.id === "Materials").value !== 1) found.push(...romanMatterFailures(label, creasedOf(id), sanctuaryOf(name, now)));
    }
    for (const p of params) if (p.id === key || p.id in around) Module.setParam(id, p.id, p.value);
    if (!same(copy(Module.meshData(id)), start)) found.push(`${name} : défauts non retrouvés après ${key}`);
  }
  return found;
};

if (all.includes(CHURCH)) {
  const id = Module.createShape(CHURCH);
  for (const belfry of [0, 1, 2]) {
    for (const materials of [0, 1, 2]) {
      const label = `${CHURCH}, Belfry=${belfry}, Materials=${materials}`;
      Module.setParam(id, "Belfry", belfry);
      Module.setParam(id, "Materials", materials);
      const mesh = copy(Module.meshData(id)), creased = creasedOf(id);
      failures.push(...materialGroupFailures(label, mesh, creased, materials !== 1 ? romanMatters(CHURCH, { doors: true, glazing: true, bells: belfry !== 2 }) : []));
      if (materials !== 1) failures.push(...romanMatterFailures(label, creased, sanctuaryOf(CHURCH, JSON.parse(Module.getParams(id)))));
      failures.push(...romanTextureFailures(label, creased, materials === 2));
    }
  }
  Module.setParam(id, "Belfry", 0);
  failures.push(...choicesFailures(CHURCH, id, [["Sanctuary", [0, 1]], ["Sanctuary steps", [0, 1, 2, 3]], ["Cornices", [0, 1, 2]], ["Corner buttresses", [0, 1], { Belfry: 1 }],
    ["Gabled portal", [1, 0]], ["Tympanum", [0, 1, 2], { "Portal width": 1.5 }], ["Spire", [0, 1, 2], { Belfry: 1 }]]));
  // Un clocher : sans lui, les contreforts tiennent tous les angles et il n'y a pas de chaîne. Un portail à
  // ressauts, assez haut pour un linteau.
  failures.push(...decorFailures(CHURCH, id, { Belfry: 0, "Portal orders": 2, "Portal width": 1.5 }));
  // Sans charpente, vantaux ni cloches : ni bois, ni sa matière.
  Module.setParam(id, "Materials", 0);
  Module.setParam(id, "Roof framing", 1);
  Module.setParam(id, "Door leaves", 2);
  Module.setParam(id, "Bells", 1);
  failures.push(...materialGroupFailures(`${CHURCH}, Roof framing=1`, copy(Module.meshData(id)), creasedOf(id), romanMatters(CHURCH, { framing: false, glazing: true })));
  Module.setParam(id, "Door leaves", 0);
  Module.setParam(id, "Bells", 0);
  Module.setParam(id, "Roof framing", 0);
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${CHURCH}`);
}

if (all.includes(BASILICA)) {
  const id = Module.createShape(BASILICA);
  for (const materials of [2, 1, 0]) {
    const label = `${BASILICA}, Materials=${materials}`;
    Module.setParam(id, "Materials", materials);
    const mesh = copy(Module.meshData(id)), creased = creasedOf(id);
    failures.push(...materialGroupFailures(label, mesh, creased, materials !== 1 ? ROMAN_MATTERS[BASILICA] : []));
    if (materials !== 1) failures.push(...romanMatterFailures(label, creased, sanctuaryOf(BASILICA, JSON.parse(Module.getParams(id)))));
    failures.push(...romanTextureFailures(label, creased, materials === 2));
  }
  failures.push(...choicesFailures(BASILICA, id, [["Sanctuary steps", [0, 1, 2, 3]], ["Tympanum", [1, 0]], ["Lower window ratio", [2, 1.5]]]));
  // Fenêtres des bas-côtés assez basses pour que leur encadrement tienne sous la corniche.
  failures.push(...decorFailures(BASILICA, id, { "Aisle window sill": 3.2 }));
  // Sans charpente : ni bois, ni sa matière.
  Module.setParam(id, "Materials", 0);
  Module.setParam(id, "Roof framing", 1);
  failures.push(...materialGroupFailures(`${BASILICA}, Roof framing=1`, copy(Module.meshData(id)), creasedOf(id), ROMAN_MATTERS[BASILICA].filter((m) => m !== "bois")));
  Module.setParam(id, "Roof framing", 0);
  // Transept : mêmes matières aux mêmes places, chaque réglage change le maillage, et un arc trop haut est refusé.
  Module.setParam(id, "Transept", 0);
  let transept = copy(Module.meshData(id));
  for (const [key, value] of [["Transept apses", 2.5], ["Gable windows", 2], ["Lombard panels", 0], ["Transept windows", 1], ["Transept projection", 5], ["Choir length", 7], ["Crossing springing", 9], ["Crossing set-back", 0.4]]) {
    if (!Module.setParam(id, key, value)) failures.push(`${BASILICA} : réglage absent, ${key}`);
    const mesh = copy(Module.meshData(id)), label = `${BASILICA}, transept, ${key}=${value}`, creased = creasedOf(id);
    if (mesh.nf === 0) failures.push(`${label} : « ${Module.shapeError(id)} »`);
    else if (Buffer.compare(Buffer.from(mesh.positions.buffer), Buffer.from(transept.positions.buffer)) === 0) failures.push(`${label} : maillage inchangé`);
    failures.push(...materialGroupFailures(label, mesh, creased, ROMAN_MATTERS[BASILICA]));
    failures.push(...romanMatterFailures(label, creased, sanctuaryOf(BASILICA, JSON.parse(Module.getParams(id)))));
    transept = mesh;
  }
  Module.setParam(id, "Crossing springing", 13);
  if (Module.meshData(id).nf !== 0 || !Module.shapeError(id).startsWith("contrainte (arcCroisee)"))
    failures.push(`${BASILICA}, arc de croisée trop haut : refus attendu, « ${Module.shapeError(id)} »`);
  Module.setParam(id, "Transept", 1);
  // Abside plus large que la nef : maillage vide, motif rendu par shapeError.
  Module.setParam(id, "Apse diameter", 12);
  const refused = Module.meshData(id).nf, error = Module.shapeError(id);
  if (refused !== 0 || !error.startsWith("contrainte (abside)"))
    failures.push(`${BASILICA} : refus attendu, ${refused} faces, « ${error} »`);
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${BASILICA}`);
}

if (all.includes(GOTHIC_CHURCH)) {
  const id = Module.createShape(GOTHIC_CHURCH);
  if (Module.regenerate(id) !== "") failures.push(`${GOTHIC_CHURCH} : OBJ texte rendu`);
  for (const materials of [2, 1, 0])
    for (const [glazing, framing] of materials === 0 ? [[0, 0], [1, 1], [0, 1]] : [[0, 0]]) {
      const label = `${GOTHIC_CHURCH}, Materials=${materials}, Glazing=${glazing}, Roof framing=${framing}`;
      for (const [key, value] of [["Materials", materials], ["Glazing", glazing], ["Roof framing", framing]])
        if (!Module.setParam(id, key, value)) failures.push(`${label} : réglage absent, ${key}`);
      const mesh = copy(Module.meshData(id)), creased = creasedOf(id);
      failures.push(...materialGroupFailures(label, mesh, creased, materials === 1 ? [] : gothicMatters({ glazing: glazing === 0, framing: framing === 0 })));
      failures.push(...romanTextureFailures(label, creased, materials === 2));
    }
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${GOTHIC_CHURCH}`);
}

if (all.includes(GOTHIC_SMALL_CHURCH)) {
  const id = Module.createShape(GOTHIC_SMALL_CHURCH), params = JSON.parse(Module.getParams(id)), start = copy(Module.meshData(id));
  const sameMesh = (a, b) => Buffer.compare(Buffer.from(a.positions.buffer), Buffer.from(b.positions.buffer)) === 0
    && Buffer.compare(Buffer.from(a.indices.buffer), Buffer.from(b.indices.buffer)) === 0;
  for (const materials of [2, 1, 0])
    for (const [glazing, framing, leaves] of materials === 0 ? [[0, 0, 0], [1, 1, 1], [0, 1, 2], [1, 0, 2]] : [[0, 0, 0]]) {
      const label = `${GOTHIC_SMALL_CHURCH}, Materials=${materials}, Glazing=${glazing}, Roof framing=${framing}, Door leaves=${leaves}`;
      for (const [key, value] of [["Materials", materials], ["Glazing", glazing], ["Roof framing", framing], ["Door leaves", leaves]])
        if (!Module.setParam(id, key, value)) failures.push(`${label} : réglage absent, ${key}`);
      const mesh = copy(Module.meshData(id)), creased = creasedOf(id);
      failures.push(...materialGroupFailures(label, mesh, creased, materials === 1 ? [] : smallChurchMatters({ glazing: glazing === 0, framing: framing === 0, doors: leaves !== 2 })));
      failures.push(...romanTextureFailures(label, creased, materials === 2));
    }
  for (const p of params) Module.setParam(id, p.id, p.value);
  // Valeurs que la grammaire admet, chacune prise seule.
  const ADMITTED = {
    "Nave width": 6.2, "Aisle width": 3.6, "Bays": 3, "Bay length": 4.3, "Choir length": 6, "Vault crown": 12, "Vault springing": 8.4, "Arcade springing": 3, "Triforium floor": 5.7,
    "Triforium": 1, "Pier diameter": 0.8, "Wall thickness": 0.8, "Buttress projection": 1.2, "Roof slope": 1, "Door leaves": 1, "Glazing": 0, "Roof framing": 1, "Segments": 48, "Materials": 1,
  };
  if (params.length !== Object.keys(ADMITTED).length) failures.push(`${GOTHIC_SMALL_CHURCH} : ${params.length} réglages, ${Object.keys(ADMITTED).length} attendus`);
  for (const p of params) {
    if (!(p.id in ADMITTED)) { failures.push(`${GOTHIC_SMALL_CHURCH} : réglage non contrôlé, ${p.id}`); continue; }
    Module.setParam(id, p.id, ADMITTED[p.id]);
    const mesh = copy(Module.meshData(id)), error = Module.shapeError(id);
    if (error || mesh.nf === 0) failures.push(`${GOTHIC_SMALL_CHURCH}, ${p.id}=${ADMITTED[p.id]} : ${mesh.nf} faces, « ${error} »`);
    else if (p.id !== "Materials" && sameMesh(mesh, start)) failures.push(`${GOTHIC_SMALL_CHURCH}, ${p.id}=${ADMITTED[p.id]} : maillage inchangé`);
    Module.setParam(id, p.id, p.value);
  }
  for (const [key, value, motif] of [["Vault crown", 10, /^contrainte \(hauteur\) : .*\(naissance\)/], ["Triforium floor", 6.5, /^contrainte \(solTriforium\) : .*triforium trop bas/], ["Bay length", 6, /^contrainte \(solTriforium\) : .*\(travee\)/]]) {
    Module.setParam(id, key, value);
    const refused = Module.meshData(id).nf, error = Module.shapeError(id);
    if (refused !== 0 || !motif.test(error)) failures.push(`${GOTHIC_SMALL_CHURCH}, ${key}=${value} : refus attendu, ${refused} faces, « ${error} »`);
    Module.setParam(id, key, params.find((p) => p.id === key)?.value);
    if (!sameMesh(copy(Module.meshData(id)), start) || Module.shapeError(id) !== "") failures.push(`${GOTHIC_SMALL_CHURCH} : défauts non retrouvés après ${key}=${value}`);
  }
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${GOTHIC_SMALL_CHURCH}`);
}

if (all.includes(VAULTED)) {
  const id = Module.createShape(VAULTED);
  for (const [belfry, spire] of [[1, 0], [1, 1], [0, 0]]) for (const materials of [2, 1, 0]) {
    const label = `${VAULTED}, Belfry=${belfry}, Spire=${spire}, Materials=${materials}`;
    Module.setParam(id, "Belfry", belfry);
    Module.setParam(id, "Spire", spire);
    Module.setParam(id, "Materials", materials);
    const mesh = copy(Module.meshData(id)), creased = creasedOf(id);
    failures.push(...materialGroupFailures(label, mesh, creased, materials !== 1 ? romanMatters(VAULTED, { framing: false, doors: true, glazing: true, bells: belfry === 1 }) : []));
    if (materials !== 1) failures.push(...romanMatterFailures(label, creased));
    failures.push(...romanTextureFailures(label, creased, materials === 2));
  }
  failures.push(...decorFailures(VAULTED, id, { Belfry: 1 }));   // sans tour, pas de cloches
  const params = JSON.parse(Module.getParams(id)), start = copy(Module.meshData(id));
  const sameMesh = (a, b) => Buffer.compare(Buffer.from(a.positions.buffer), Buffer.from(b.positions.buffer)) === 0
    && Buffer.compare(Buffer.from(a.indices.buffer), Buffer.from(b.indices.buffer)) === 0;
  if (params.length !== 45) failures.push(`${VAULTED} : ${params.length} réglages, 45 attendus`);
  // Valeurs que la grammaire admet, chacune prise seule ; `Materials` est vu plus haut. Les réglages de `OF_TOWER` et de
  // `OF_AISLE_APSES` sont jugés sur l'édifice à tour, ou à absidioles, et sans effet sans elles.
  const OF_TOWER = { "Spire": 1, "Bell openings": 1, "Bell opening width": 1.2, "Belfry width": 6, "Bells": 1 };
  const OF_AISLE_APSES = { "Aisle apse diameter": 2.3, "Aisle apse height": 6 };
  const ADMITTED = {
    "Nave width": 5.5, "Aisle width": 3.4, "Bay length": 5, "Bays": 4, "Wall thickness": 1.1, "Outer wall height": 12.2,
    "Roof slope": 0.8, "Vault springing": 12.3, "Vault pointedness": 0.5, "Aisle vaults": 1, "Rib projection": 0.36, "Pier width": 1.3,
    "Arcade springing": 9, "Arcade pointedness": 0.71, "Impost projection": 0, "Column diameter": 0.5, "Apse diameter": 4.4, "Apse height": 9,
    "Apse windows": 1, "Aisle apses": 0, "Window width": 0.6, "Window ratio": 2.5, "Window splay": 1.4, "Window pointedness": 0.71, "Aisle window sill": 5,
    "Facade window sill": 7.8, "Portal width": 1.6, "Portal orders": 1, "Portal pointedness": 1, "Buttress projection": 0,
    "Belfry": 1, "Cornices": 1, "Facade": 0, "Opening surrounds": 1, "Door leaves": 1, "Glazing": 1, "Segments": 48,
  };
  // Réglages `of` de l'option `option` : avec elle, chacun change le maillage ; sans elle, aucun. Rend l'édifice qui a l'option.
  const judgeOption = (option, on, off, of) => {
    Module.setParam(id, option, on);
    const whole = copy(Module.meshData(id));
    for (const [key, value] of Object.entries(of)) {
      const usual = params.find((p) => p.id === key)?.value;
      if (!Module.setParam(id, key, value)) { failures.push(`${VAULTED} : réglage absent, ${key}`); continue; }
      const mesh = copy(Module.meshData(id)), error = Module.shapeError(id);
      if (error || mesh.nf === 0 || sameMesh(mesh, whole)) failures.push(`${VAULTED}, ${option}=${on}, ${key}=${value} : ${mesh.nf} faces, « ${error} », ou maillage inchangé`);
      Module.setParam(id, option, off);
      if (!sameMesh(copy(Module.meshData(id)), start)) failures.push(`${VAULTED}, ${option}=${off}, ${key}=${value} : maillage changé`);
      Module.setParam(id, option, on);
      Module.setParam(id, key, usual);
    }
    return whole;
  };
  const chapels = judgeOption("Aisle apses", 0, 1, OF_AISLE_APSES);
  // Absidioles plus larges que le bas-côté, toit au-dessus de la corniche de l'abside.
  for (const [key, value, motif] of [["Aisle apse diameter", 2.6, /^contrainte \(absidiole\) : .*elargir les bas-cotes/], ["Aisle apse height", 7.6, /^contrainte \(hauteurAbsidioles\) : .*baisser les absidioles/]]) {
    Module.setParam(id, key, value);
    const refused = Module.meshData(id).nf, error = Module.shapeError(id);
    if (refused !== 0 || !motif.test(error)) failures.push(`${VAULTED}, absidioles, ${key}=${value} : refus attendu, ${refused} faces, « ${error} »`);
    Module.setParam(id, key, params.find((p) => p.id === key)?.value);
    if (!sameMesh(copy(Module.meshData(id)), chapels) || Module.shapeError(id) !== "") failures.push(`${VAULTED} : absidioles non retrouvées après ${key}=${value}`);
  }
  Module.setParam(id, "Aisle apses", 1);
  const tower = judgeOption("Belfry", 1, 0, OF_TOWER);
  // Tour devant les fenêtres des bas-côtés, baies plus larges qu'elle : maillage vide, motif, puis retour à l'identique.
  for (const [key, value, motif] of [["Belfry width", 9.6, /^contrainte \(largeurClocher\) : .*tour devant les fenetres/], ["Bell openings", 3, /^contrainte \(baie\) : .*elargir la tour/]]) {
    Module.setParam(id, key, value);
    const refused = Module.meshData(id).nf, error = Module.shapeError(id);
    if (refused !== 0 || !motif.test(error)) failures.push(`${VAULTED}, tour, ${key}=${value} : refus attendu, ${refused} faces, « ${error} »`);
    Module.setParam(id, key, params.find((p) => p.id === key)?.value);
    if (!sameMesh(copy(Module.meshData(id)), tower) || Module.shapeError(id) !== "") failures.push(`${VAULTED} : tour non retrouvée après ${key}=${value}`);
  }
  // Façade nue sur la tour, puis portail trop haut pour la fenêtre d'une façade à arcatures : elles ne lèvent ni n'ajoutent aucun refus.
  Module.setParam(id, "Facade", 0);
  if (sameMesh(copy(Module.meshData(id)), tower) || Module.shapeError(id) !== "") failures.push(`${VAULTED}, tour, Facade=0 : « ${Module.shapeError(id)} », ou maillage inchangé`);
  Module.setParam(id, "Belfry", 0);
  Module.setParam(id, "Facade", 1);
  Module.setParam(id, "Portal width", 4);
  if (Module.meshData(id).nf !== 0 || !Module.shapeError(id).startsWith("contrainte (appuiFacade)")) failures.push(`${VAULTED}, Facade=1, Portal width=4 : refus attendu, « ${Module.shapeError(id)} »`);
  Module.setParam(id, "Portal width", params.find((p) => p.id === "Portal width")?.value);
  failures.push(...choicesFailures(VAULTED, id, [["Cornices", [0, 1, 2]], ["Facade", [1, 0]]]));
  for (const p of params) {
    if (p.id === "Materials" || p.id in OF_TOWER || p.id in OF_AISLE_APSES) continue;
    if (!(p.id in ADMITTED)) { failures.push(`${VAULTED} : réglage non contrôlé, ${p.id}`); continue; }
    Module.setParam(id, p.id, ADMITTED[p.id]);
    const mesh = copy(Module.meshData(id)), error = Module.shapeError(id);
    if (error || mesh.nf === 0) failures.push(`${VAULTED}, ${p.id}=${ADMITTED[p.id]} : ${mesh.nf} faces, « ${error} »`);
    else if (sameMesh(mesh, start)) failures.push(`${VAULTED}, ${p.id}=${ADMITTED[p.id]} : maillage inchangé`);
    Module.setParam(id, p.id, p.value);
  }
  // Abside plus large que la nef, toit qui coupe le berceau, arcs plus saillants que les chapiteaux, arcades en tiers-point sous une
  // naissance trop basse : maillage vide, motif rendu par shapeError ; le réglage remis, le même maillage revient et le motif s'efface.
  for (const [key, value, subject] of [["Apse diameter", 8, "abside"], ["Roof slope", 0.6, "pente"], ["Rib projection", 0.4, "doubleau"], ["Arcade pointedness", 1, "arcade"]]) {
    Module.setParam(id, key, value);
    const refused = Module.meshData(id).nf, error = Module.shapeError(id);
    if (refused !== 0 || !error.startsWith(`contrainte (${subject})`))
      failures.push(`${VAULTED}, ${key}=${value} : refus attendu, ${refused} faces, « ${error} »`);
    Module.setParam(id, key, params.find((p) => p.id === key)?.value);
    const back = copy(Module.meshData(id));
    if (!sameMesh(back, start) || Module.shapeError(id) !== "") failures.push(`${VAULTED} : défauts non retrouvés après ${key}=${value}`);
  }
  // Voûtes d'arêtes : deux maillages distincts, sans et avec doubleaux ; bas-côté plus large que la travée, arcades dans les lunettes.
  Module.setParam(id, "Aisle vaults", 1);
  const groin = copy(Module.meshData(id));
  Module.setParam(id, "Aisle vaults", 2);
  const ribbed = copy(Module.meshData(id));
  if (Module.shapeError(id) !== "" || ribbed.nf <= groin.nf) failures.push(`${VAULTED}, Aisle vaults=2 : ${ribbed.nf} faces contre ${groin.nf}, « ${Module.shapeError(id)} »`);
  for (const [key, value, motif] of [["Aisle width", 4.7, /^contrainte \(basCote\) : .*travee/], ["Arcade pointedness", 0.71, /^contrainte \(arcade\) : .*baisser \(arcade\)/]]) {
    Module.setParam(id, key, value);
    const refused = Module.meshData(id).nf, error = Module.shapeError(id);
    if (refused !== 0 || !motif.test(error)) failures.push(`${VAULTED}, voûtes d'arêtes, ${key}=${value} : refus attendu, ${refused} faces, « ${error} »`);
    Module.setParam(id, key, params.find((p) => p.id === key)?.value);
    if (!sameMesh(copy(Module.meshData(id)), ribbed) || Module.shapeError(id) !== "") failures.push(`${VAULTED} : voûtes d'arêtes non retrouvées après ${key}=${value}`);
  }
  Module.setParam(id, "Aisle vaults", 0);
  if (!sameMesh(copy(Module.meshData(id)), start)) failures.push(`${VAULTED} : défauts non retrouvés après Aisle vaults`);
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${VAULTED}`);
}

if (all.includes(PROVENCE)) {
  const id = Module.createShape(PROVENCE);
  const read = () => JSON.parse(Module.getParams(id)), params = read(), start = copy(Module.meshData(id));
  const sameMesh = (a, b) => Buffer.compare(Buffer.from(a.positions.buffer), Buffer.from(b.positions.buffer)) === 0
    && Buffer.compare(Buffer.from(a.indices.buffer), Buffer.from(b.indices.buffer)) === 0;
  for (const facade of [1, 0]) for (const materials of [2, 1, 0]) {
    const label = `${PROVENCE}, Facade=${facade}, Materials=${materials}`;
    Module.setParam(id, "Facade", facade);
    Module.setParam(id, "Materials", materials);
    const mesh = copy(Module.meshData(id)), creased = creasedOf(id);
    failures.push(...materialGroupFailures(label, mesh, creased, materials !== 1 ? ROMAN_MATTERS[PROVENCE] : []));
    if (materials !== 1) failures.push(...romanMatterFailures(label, creased, sanctuaryOf(PROVENCE, read())));
    failures.push(...romanTextureFailures(label, creased, materials === 2));
  }
  failures.push(...decorFailures(PROVENCE, id, {}));
  failures.push(...choicesFailures(PROVENCE, id, [["Facade", [0, 1]], ["Sanctuary steps", [0, 1, 5]], ["Buttress projection", [0, 1.5]], ["Niche depth", [0, 0.75]]]));
  // Valeurs que la grammaire admet, chacune prise seule.
  const ADMITTED = {
    "Nave width": 5.8, "Bays": 4, "Bay length": 5.5, "Vault springing": 8.5, "Vault crown": 11.9, "Ridge height": 13, "Roof slope": 0.5, "Niche depth": 0.6,
    "Back wall thickness": 1.2, "Niche width": 3.6, "Niche springing": 5.4, "Pilaster projection": 0.3, "Rib half-width": 0.4, "Buttress projection": 1.2,
    "Buttress width": 1.1, "Apse diameter": 4.4, "Apse height": 5.4, "Sanctuary steps": 3, "Window width": 0.6, "Window ratio": 3,
    "Facade": 1, "Door leaves": 1, "Glazing": 0, "Segments": 48, "Materials": 1,
  };
  if (params.length !== Object.keys(ADMITTED).length) failures.push(`${PROVENCE} : ${params.length} réglages, ${Object.keys(ADMITTED).length} attendus`);
  for (const p of params) {
    if (!(p.id in ADMITTED)) { failures.push(`${PROVENCE} : réglage non contrôlé, ${p.id}`); continue; }
    Module.setParam(id, p.id, ADMITTED[p.id]);
    const mesh = copy(Module.meshData(id)), error = Module.shapeError(id);
    if (error || mesh.nf === 0) failures.push(`${PROVENCE}, ${p.id}=${ADMITTED[p.id]} : ${mesh.nf} faces, « ${error} »`);
    else if (p.id !== "Materials" && sameMesh(mesh, start)) failures.push(`${PROVENCE}, ${p.id}=${ADMITTED[p.id]} : maillage inchangé`);
    Module.setParam(id, p.id, p.value);
  }
  // Voûte trop près de la tuile, clef sous le plein cintre, abside aussi large que la nef : maillage vide, motif qui nomme un réglage ; puis retour.
  for (const [key, value, motif] of [["Ridge height", 12.3, /^contrainte \(faite\) : .*\(clef\)/], ["Vault crown", 11.4, /^contrainte \(clef\) : .*\(imposte\)/], ["Apse diameter", 6, /^contrainte \(abside\) : .*\(largeur\)/]]) {
    Module.setParam(id, key, value);
    const refused = Module.meshData(id).nf, error = Module.shapeError(id);
    if (refused !== 0 || !motif.test(error)) failures.push(`${PROVENCE}, ${key}=${value} : refus attendu, ${refused} faces, « ${error} »`);
    Module.setParam(id, key, params.find((p) => p.id === key)?.value);
    if (!sameMesh(copy(Module.meshData(id)), start) || Module.shapeError(id) !== "") failures.push(`${PROVENCE} : défauts non retrouvés après ${key}=${value}`);
  }
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${PROVENCE}`);
}

// MTL d'une archive OBJ (en-têtes locaux du zip), "" s'il manque.
function mtlOf(zip) {
  const b = Buffer.from(zip);
  for (let p = 0; p + 30 < b.length && b.readUInt32LE(p) === 0x04034b50;) {
    const size = b.readUInt32LE(p + 18), nameEnd = p + 30 + b.readUInt16LE(p + 26), start = nameEnd + b.readUInt16LE(p + 28);
    const raw = b.subarray(start, start + size);
    if (b.toString("latin1", p + 30, nameEnd).endsWith(".mtl"))
      return (b.readUInt16LE(p + 8) === 8 ? inflateRawSync(raw) : raw).toString("utf8");
    p = start + size;
  }
  return "";
}

// Export OBJ des matières texturées, par la forme puis par un graphe ; une forme sans image ne
// déclare pas de perte.
for (const [name, type] of [[CHURCH, "shape.romanesque.church"], [BASILICA, "shape.romanesque.basilica"], [VAULTED, "shape.romanesque.vaulted"], [PROVENCE, "shape.romanesque.provence"], [GOTHIC_CHURCH, "shape.gothic.church"], [GOTHIC_SMALL_CHURCH, "shape.gothic.small_church"]]) {
  if (!all.includes(name)) continue;
  const id = Module.createShape(name);
  Module.setParam(id, "Materials", 0);
  if (Module.exportObj(id, "x").loss !== undefined) failures.push(`${name}, OBJ en couleurs : perte déclarée`);
  Module.setParam(id, "Materials", 2);
  const byShape = Module.exportObj(id, "x");
  failures.push(...flattenedObjFailures(`${name}, OBJ`, byShape.loss, mtlOf(byShape.bytes.slice()), ROMAN_MATTERS[name]));
  Module.destroyShape(id);
  Module.graphReset();
  const node = Module.graphAddNode(type, 0, 0);
  if (!Module.graphSetInt(node, "Materials", 2)) failures.push(`${name}, graphe : Materials refusé`);
  if (!Module.graphSetInt(node, "Glazing", 0)) failures.push(`${name}, graphe : Glazing refusé`);
  Module.graphEvaluate(node);
  const seen = Module.graphMeshView(0).materials;
  if (!seen.some((m) => m.name === "verre")) failures.push(`${name}, graphe : pas de verre`);
  checkOpacity(`${name}, graphe, opacité`, seen);
  const byGraph = Module.graphExportObjZip(0, "x");
  failures.push(...flattenedObjFailures(`${name}, OBJ du graphe`, byGraph.loss, mtlOf(byGraph.bytes.slice()), name === GOTHIC_CHURCH ? gothicMatters({ glazing: true }) : name === GOTHIC_SMALL_CHURCH ? smallChurchMatters({ glazing: true }) : name === PROVENCE ? [...ROMAN_MATTERS[name], "verre"] : ROMAN_MATTERS[name]));
  Module.graphReset();
}

// Export pour l'impression 3D ; l'abside donnée est plus large que la nef ne l'admet.
if (all.includes(CHURCH)) failures.push(...printExportFailures(Module, CHURCH, 5.9));
if (all.includes(BASILICA)) failures.push(...printExportFailures(Module, BASILICA, 9));
if (all.includes(GOTHIC_CHURCH)) failures.push(...gothicPrintFailures(Module, GOTHIC_CHURCH));
if (all.includes(GOTHIC_SMALL_CHURCH)) failures.push(...smallChurchPrintFailures(Module, GOTHIC_SMALL_CHURCH));
if (all.includes(VAULTED)) failures.push(...printExportFailures(Module, VAULTED, 5.5), ...printedVariantFailures(Module, VAULTED, { Belfry: 1 }), ...printedVariantFailures(Module, VAULTED, { "Aisle apses": 0 }), ...printedVariantFailures(Module, VAULTED, { "Aisle vaults": 2 }));
if (all.includes(PROVENCE)) failures.push(...printExportFailures(Module, PROVENCE, 6), ...printedVariantFailures(Module, PROVENCE, { "Facade": 1 }), ...printedVariantFailures(Module, PROVENCE, { "Glazing": 0 }));
if (all.includes(THOLOS)) failures.push(...unprintableFailures(Module, THOLOS));

// SVG en couleurs : un remplissage à demi transparent, et un trait sans remplissage qui en prend
// la couleur, absente. Leur alpha est dans le GLB, et n'est pas transmis à l'affichage.
{
  const label = "SVG en couleurs", path = "/tmp/check_opacity.svg";
  Module.FS.writeFile(path, `<svg xmlns="http://www.w3.org/2000/svg" width="40" height="20">
    <rect x="1" y="1" width="8" height="8" fill="#ff0000" fill-opacity="0.5"/>
    <path d="M20 5 L38 5" fill="none" stroke="#0000ff" stroke-width="2"/></svg>`);
  Module.graphReset();
  const file = Module.graphAddNode("file.ref", 0, 0), svg = Module.graphAddNode("svg.extrude.colored", 0, 0);
  if (!Module.graphSetString(file, "path", path)) failures.push(`${label} : path refusé`);
  if (!Module.graphSetBool(svg, "strokeUsesStrokeColor", false)) failures.push(`${label} : strokeUsesStrokeColor refusé`);
  Module.graphConnect(file, 0, svg, 0);
  Module.graphEvaluate(svg);
  const seen = Module.graphMeshView(0).materials;
  const colours = seen.map((m) => [m.kind, m.r, m.g, m.b].join()).join(" ");
  if (colours !== "color,1,0,0 color,0,0,0") failures.push(`${label} : matières « ${colours} »`);
  checkOpacity(label, seen);
  const glb = Buffer.from(Module.graphExportGlb(0, "x").bytes.slice());
  const alphas = glb.length < 20 ? [] : JSON.parse(glb.toString("utf8", 20, 20 + glb.readUInt32LE(12)))
    .materials.map((m) => m.pbrMetallicRoughness.baseColorFactor?.[3] ?? 1);
  if (!(alphas.length === 2 && Math.abs(alphas[0] - 0.5) < 0.01 && alphas[1] === 0)) failures.push(`${label} : alphas du GLB ${alphas}`);
  Module.graphReset();
}

if (all.includes(THOLOS)) {
  const id = Module.createShape(THOLOS);
  for (let c = 0; c < 8; c++) {
    const settings = { Type: c & 1, Roof: (c >> 1) & 1, Pedestals: c >> 2 };
    const label = `${THOLOS}, ${Object.entries(settings).map((s) => s.join("=")).join(", ")}`;
    for (const [key, value] of Object.entries(settings)) Module.setParam(id, key, value);
    Module.setParam(id, "Materials", 1);
    const plain = copy(Module.meshData(id));
    failures.push(...materialGroupFailures(`${label}, Materials=1`, plain, creasedOf(id), []));
    Module.setParam(id, "Materials", 0);
    const creased = creasedOf(id);
    failures.push(...materialGroupFailures(`${label}, Materials=0`, plain, creased, tholosMatters(settings.Type, settings.Roof)));
    failures.push(...tholosMatterFailures(label, creased));
  }
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${THOLOS}`);
}

if (all.includes(TEMPLE)) {
  const id = Module.createShape(TEMPLE);
  Module.setParam(id, "Interior", 0);
  Object.entries(TEMPLE_MATTERS).forEach(([monument, matters], index) => {
    Module.setParam(id, "Monument", index);
    Module.setParam(id, "Materials", 1);
    const plain = copy(Module.meshData(id));
    Module.setParam(id, "Materials", 0);
    const creased = creasedOf(id), label = `${TEMPLE}, ${monument}, Materials=0`;
    failures.push(...materialGroupFailures(label, plain, creased, matters[0]));
    failures.push(...templeMatterFailures(label, monument, creased));
  });
  Module.destroyShape(id);
} else {
  failures.push(`forme absente du catalogue : ${TEMPLE}`);
}

if (glazedModels === 0) failures.push("opacité : aucun modèle vitré contrôlé");
if (paramsChecked === 0) failures.push("getParams : aucun paramètre contrôlé");
if (!probeDetected) failures.push("détecteur stderr inopérant : la sonde n'a pas été vue");
if (stderrLines.length !== 0) failures.push(`${stderrLines.length} ligne(s) écrite(s) sur stderr par le module`);

const report = {
  total: all.length,
  expectedTotal,
  gothic,
  expectedGothic,
  counts,
  paramsChecked,
  groupedShapes,
  glazedModels,
  stderrLines,
  stderrProbeDetected: probeDetected,
  failures,
};
process.stdout.write(`${JSON.stringify(report, null, 2)}\n`);

if (failures.length !== 0) {
  for (const f of failures) process.stderr.write(`ÉCHEC : ${f}\n`);
  process.exit(1);
}
process.stderr.write(`check_module : ${all.length} formes, dont ${gothic.length} gothiques, maillages non vides, stderr muet\n`);
