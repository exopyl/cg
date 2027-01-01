// Contrôle des textes et des modèles de maker/web/js/gothic_church.js, la page « Église gothique », contre le module et la grammaire.
//
// Usage : node cgwasm/tools/check_gothic_church_page.mjs <répertoire de maker.js>
//
//   - chaque réglage du module a son libellé français, ses choix traduits dans l'ordre, et son nom de la grammaire (`EXPECTED`, et la table
//     de parameterized_gothic_church.cpp) ; aucun libellé de trop ;
//   - chaque contrainte de la grammaire a son motif accentué, plus proche d'elle que de toute autre ; un refus affiché nomme le réglage, sans chemin de fichier ;
//   - les modèles sont admis, reconnus, et tous sauf le courant ont les valeurs du plan (gothic_church_plan.md, « Second modèle », « Modèle Soissons », « Modèle Longpont ») ; les réglages gardés ne changent pas ;
//   - écarts de l'impression accentués.
//
// Sans navigateur : le panneau et les messages affichés ne sont pas vus ici. Code 1 à la première différence.

import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import path from "node:path";
import { pathToFileURL } from "node:url";
import { KEPT, LABELS, MODELS, MOTIVES, SHAPE, frenchNote, frenchRefusal, modelOf, modelValues } from "../../maker/web/js/gothic_church.js";

const dir = process.argv[2];
if (!dir) { process.stderr.write("usage : node check_gothic_church_page.mjs <répertoire de maker.js>\n"); process.exit(2); }
const { default: createMakerModule } = await import(pathToFileURL(path.resolve(dir, "maker.js")).href);
const bytes = readFileSync(path.resolve(dir, "maker.wasm"));
const Module = await new Promise((resolve, reject) => {
  createMakerModule({ instantiateWasm(imports, done) { WebAssembly.instantiate(bytes, imports).then((r) => done(r.instance, r.module)).catch(reject); return {}; } }).then(resolve, reject);
});

const grammar = readFileSync(new URL("../../src/cgarchi/data/grammar_gothic_church.grammar", import.meta.url), "utf8");
const id = Module.createShape(SHAPE);
const read = () => JSON.parse(Module.getParams(id));
const defaults = read();

assert.deepEqual(Object.keys(LABELS).sort(), defaults.map((p) => p.id).sort(), "un libellé par réglage");
assert.deepEqual(Object.values(LABELS).map((l) => l.grammar).sort(), [...grammar.matchAll(/^param (\w+) /gm)].map((m) => m[1]).sort(), "noms de la grammaire");
for (const p of defaults) assert.equal(LABELS[p.id].choices?.length, p.choices?.length, `choix de ${p.id}`);
assert.equal(new Set(Object.values(LABELS).map((l) => l.label)).size, defaults.length, "libellés distincts");

// Réglage -> nom de la grammaire, mot que le libellé contient.
const EXPECTED = {
  "Nave width": ["largeur", "Largeur de la nef"], "Nave height ratio": ["elancement", "Hauteur sous clef"], "Bays": ["travees", "Nombre de travées"],
  "Bay length ratio": ["travee", "Longueur d'une travée"], "Aisle width ratio": ["basCote", "Largeur d'un bas-côté"], "Arch pointedness": ["brisure", "Brisure des voûtes"],
  "Arcade pointedness": ["brisureArcades", "grandes arcades"], "Clerestory sill slope height": ["glacis", "Appui en pente"], "Web rise": ["bombement", "Bombement"],
  "Arcade springing level": ["chapiteau", "Chapiteaux"], "Triforium floor level": ["triforium", "Sol du triforium"], "Clerestory sill level": ["appui", "Appui des fenêtres hautes"],
  "Nave wall top level": ["arase", "Haut des murs"], "Lancets": ["lancettes", "Lancettes"], "Glazing": ["vitrages", "Vitrages"], "Aisle wall thickness": ["murBasCote", "murs des bas-côtés"],
  "Buttress projection": ["contrefort", "contreforts"], "Flyer soffit level": ["teteArc", "dessous"], "Flyer top level": ["teteRampant", "dessus"], "Flyer slope": ["rampant", "Pente de l'arc-boutant"],
  "Flyer pier ratio": ["culee", "culées"], "Roof slope": ["comble", "Pente du toit"], "Roof framing": ["charpente", "Charpente"], "Web thickness": ["voutain", "voûtains"],
  "Segments": ["segments", "segments"], "Materials": ["materiaux", "Matières"],
};
const CHOICES = { Yes: "Oui", No: "Non", "By width": "Selon la largeur", Two: "Deux", Four: "Quatre" }, MATERIALS = { Yes: "Couleurs", No: "Aucune", Textured: "Textures" };
const source = readFileSync(new URL("../../src/cgarchi/parameterized_gothic_church.cpp", import.meta.url), "utf8");
const table = Object.fromEntries([...source.matchAll(/^\t\t\{"([^"]+)", "(\w+)", &S::/gm)].map((m) => [m[1], m[2]]));
assert.deepEqual(Object.fromEntries(Object.entries(EXPECTED).map(([key, [name]]) => [key, name])), table, "noms de la grammaire, dans la forme");
for (const p of defaults) {
  const [name, word] = EXPECTED[p.id];
  assert.equal(LABELS[p.id].grammar, name, `nom de la grammaire de ${p.id}`);
  assert.ok(LABELS[p.id].label.includes(word), `libellé de ${p.id} : ${LABELS[p.id].label}`);
  assert.deepEqual(LABELS[p.id].choices, p.choices?.map((c) => (p.id === "Materials" ? MATERIALS : CHOICES)[c]), `choix de ${p.id}`);
}

const motives = [...grammar.matchAll(/^require .* "([^"]+)"$/gm)].map((m) => m[1]);
assert.ok(motives.length > 10);
assert.deepEqual(Object.keys(MOTIVES).sort(), motives.sort(), "un motif accentué par contrainte");

const plain = (text) => new Set(text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().match(/[a-z0-9]{3,}/g));
for (const [motive, text] of Object.entries(MOTIVES)) {
  const words = plain(text), share = (m) => { const own = [...plain(m)]; return own.filter((w) => words.has(w)).length / own.length; };
  const nearest = motives.filter((m) => m !== motive).reduce((most, m) => Math.max(most, share(m)), 0);
  assert.ok(share(motive) > nearest && share(motive) >= 0.5, `motif « ${motive} » : ${text}`);
}

const set = (values) => { for (const [key, value] of Object.entries(values)) assert.ok(Module.setParam(id, key, value), key); };
set({ Bays: 5, Glazing: 0, Materials: 2 });
for (const model of Object.keys(MODELS)) {
  set(modelValues(model, defaults));
  assert.ok(Module.meshData(id).nf > 0, `modèle ${model} : ${Module.shapeError(id)}`);
  assert.equal(modelOf(read(), defaults), model);
  const now = Object.fromEntries(read().map((p) => [p.id, p.value]));
  assert.deepEqual([now.Bays, now.Glazing, now.Materials], [5, 0, 2], "réglages gardés");
  assert.ok(Math.abs(now["Nave height ratio"] - (MODELS[model]["Nave height ratio"] ?? 2)) < 1e-6);
}
const plan = readFileSync(new URL("../../src/cgarchi/docs/gothic_church_plan.md", import.meta.url), "utf8");
for (const [model, title] of [["elance", "Second modèle"], ["soissons", "Modèle Soissons"], ["longpont", "Modèle Longpont"]]) {
  const [, values] = new RegExp(`^\\*\\*${title}\\*\\*.*?\`([^\`]+)\``, "m").exec(plan);
  assert.deepEqual(Object.entries(MODELS[model]).map(([key, value]) => `${LABELS[key].grammar}=${value}`).sort(), values.split(" ").sort(), `${title}, valeurs du plan`);
}
for (const key of KEPT) assert.ok(defaults.some((p) => p.id === key), key);
set({ "Roof slope": 1.7 });
assert.equal(modelOf(read(), defaults), "personnalise");

set(modelValues("courant", defaults));
set({ "Triforium floor level": 0.45 });
assert.equal(Module.meshData(id).nf, 0);
assert.equal(frenchRefusal(Module.shapeError(id)),
  "la voûte du bas-côté monte plus haut que le sol du triforium. Réglage en cause : « Sol du triforium (× hauteur) ».");
set({ "Triforium floor level": 0.4715, "Web thickness": 0.1 });
assert.equal(frenchRefusal(Module.exportPrint(id, "x", "stl", "aucun", 200, 0.2).refused),
  "la voûte du bas-côté monte plus haut que le sol du triforium, une fois les voûtains épaissis de 0,1 à 0,16 m pour l'impression au 1/200 ; " +
  "imprimer plus grand ou changer ce réglage. Réglage en cause : « Sol du triforium (× hauteur) ».");
assert.equal(frenchRefusal("exception : bad alloc"), "exception : bad alloc");

set(modelValues("courant", defaults));
assert.deepEqual(Module.exportPrint(id, "x", "stl", "aucun", 200, 0.2).notes.map(frenchNote), [
  "Vitrages et barlotières retirés à toute échelle : 0,05 et 0,11 mm imprimés",
  "Charpente retirée à toute échelle : elle ne se voit que par les jours de la façade",
  "Voûtains épaissis de 0,12 à 0,16 m, soit 0,8 mm imprimés",
  "Toit de la nef épaissi par-dessous de 0,132 à 0,16 m, soit 0,8 mm imprimés",
  "Voûtains de 0,59 mm au plus mince, entre deux facettes",
]);
assert.equal(Module.exportPrint(id, "x", "stl", "aucun", 300, 0.2).notes.map(frenchNote)[4],
  "Sous 0,8 mm à cette échelle, et laissés tels : voûtains 0,67 mm, toit de la nef 0,67 mm, toits des bas-côtés 0,57 mm, meneaux 0,53 mm, " +
  "colonnettes 0,73 mm, ogives 0,77 mm");
Module.destroyShape(id);
console.log(`check_gothic_church_page : ${defaults.length} réglages, ${motives.length} motifs et ${Object.keys(MODELS).length} modèles conformes`);
