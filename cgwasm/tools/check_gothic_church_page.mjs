// Contrôle des textes et des modèles de maker/web/js/gothic_church.js, la page « Église gothique », contre le module et la grammaire.
//
// Usage : node cgwasm/tools/check_gothic_church_page.mjs <répertoire de maker.js>
//
//   - chaque réglage du module a son libellé français, ses choix traduits dans l'ordre, et son nom de la grammaire (`EXPECTED`, et la table
//     de parameterized_gothic_church.cpp) ; aucun libellé de trop ;
//   - chaque contrainte de la grammaire a son motif accentué, plus proche d'elle que de toute autre ; un refus affiché nomme des réglages du panneau et le sens où les changer, sans chemin de fichier ;
//     le premier conseil vise le réglage que la grammaire met en cause ;
//   - les modèles sont admis, reconnus, et tous sauf le courant ont les valeurs du plan (gothic_church_plan.md, « Second modèle », « Modèle Soissons », « Modèle Longpont », « Modèle Braisne ») ; les réglages gardés ne changent pas ; chacun a sa région et son texte, et une option de la page ;
//   - écarts de l'impression accentués.
//
// Sans navigateur : le panneau et les messages affichés ne sont pas vus ici. Code 1 à la première différence.

import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import path from "node:path";
import { pathToFileURL } from "node:url";
import { ADVICE, KEPT, LABELS, MODELS, MOTIVES, NOTES, SHAPE, frenchNote, frenchRefusal, modelNote, modelOf, modelValues } from "../../maker/web/js/gothic_church.js";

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
  "Flyer tiers": ["batteries", "superposés"], "Lower flyer soffit level": ["teteArcBas", "du bas, dessous"], "Lower flyer top level": ["teteRampantBas", "du bas, dessus"],
  "Nave piers": ["piles", "Piles"], "West front": ["facade", "Façade"],
  "Flyer pier ratio": ["culee", "culées"], "Roof slope": ["comble", "Pente du toit"], "Roof framing": ["charpente", "Charpente"], "Web thickness": ["voutain", "voûtains"],
  "Segments": ["segments", "segments"], "Materials": ["materiaux", "Matières"],
};
const CHOICES = { Yes: "Oui", No: "Non", "By width": "Selon la largeur", One: "Un", Two: "Deux", Four: "Quatre", Single: "Une, sans remplage", "Four columns": "Quatre colonnes", "One shaft": "Une colonnette", Round: "Rondes",
  Plain: "Nue", "Gabled porch": "Pignon, rose et porche" }, MATERIALS = { Yes: "Couleurs", No: "Aucune", Textured: "Textures" };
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

const culprit = Object.fromEntries([...grammar.matchAll(/^require .* : (\w+) "([^"]+)"$/gm)].map((m) => [m[2], m[1]]));
for (const motive of motives.filter((m) => m !== "nombre de lancettes autre que 1, 2 et 4")) {   // la liste du panneau ne le permet pas
  assert.ok(ADVICE[motive]?.every((step) => /^[↑↓]/.test(step) && Object.hasOwn(LABELS, step.slice(1))), `conseils de « ${motive} »`);
  assert.equal(LABELS[ADVICE[motive][0].slice(1)].grammar, culprit[motive], `premier conseil de « ${motive} »`);
}
assert.equal(Object.keys(ADVICE).length, motives.length - 1);

const bare = (text) => text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase();
const plain = (text) => new Set(bare(text).match(/[a-z0-9]{3,}/g));
// Suites de deux mots : « arc-boutant trop bas » et « arc-boutant du bas » ont les mêmes mots longs.
const pairs = (text) => { const w = bare(text).match(/[a-z0-9]+/g); return new Set(w.slice(1).map((word, i) => `${w[i]} ${word}`)); };
const likeness = (a, b) => { const p = pairs(a), q = pairs(b), both = [...p].filter((x) => q.has(x)).length; return both / (p.size + q.size - both); };
for (const [motive, text] of Object.entries(MOTIVES)) {
  const words = plain(text), share = (m) => { const own = [...plain(m)]; return own.filter((w) => words.has(w)).length / own.length; };
  const nearest = motives.filter((m) => m !== motive).reduce((most, m) => Math.max(most, likeness(m, text)), 0);
  assert.ok(likeness(motive, text) > nearest && share(motive) >= 0.5, `motif « ${motive} » : ${text}`);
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
const html = readFileSync(new URL("../../maker/web/church_gothic.html", import.meta.url), "utf8");
assert.deepEqual([...html.matchAll(/<option value="(\w+)"/g)].map((m) => m[1]), [...Object.keys(MODELS), "personnalise"], "options de la page");
assert.deepEqual(Object.keys(NOTES), Object.keys(MODELS));
for (const model of ["soissons", "longpont"]) assert.equal(modelNote(model).region, "Région : Soissonnais");
for (const [model, from] of [["braisne"], ["personnalise", "braisne"]]) assert.equal(modelNote(model, from).region, "Région : Laonnais (école, d'après Choisy)");
for (const text of [html, NOTES.braisne.text]) assert.doesNotMatch(text, /Braisne[^.;]*Soissonnais/, "Braisne : école du Laonnais");
assert.match(modelNote("personnalise", "soissons", true).text, /« Soissons ».*d'après Braisne, du Laonnais/);   // facade a pignon posee sur un autre modele
assert.match(modelNote("personnalise", "braisne", true).text, /d'après Braisne, du Laonnais/);
assert.doesNotMatch(modelNote("personnalise", "soissons").text, /Braisne/);
assert.equal(modelNote("courant").region, "Région : Île-de-France et Picardie");
for (const key of ["West front", "Flyer tiers", "Nave piers"]) assert.equal(defaults.find((p) => p.id === key).value, 0, `${key} : trait d'un modèle, absent par défaut`);
const values = Object.fromEntries([...source.matchAll(/^\t\t\{"([^"]+)", "\w+", &S::\w+, \{([^}]*)\}, \{([^}]*)\}\}/gm)].map((m) => {
  const [shown, written] = [m[2], m[3]].map((list) => [...list.matchAll(/"([^"]*)"/g)].map((w) => w[1]));
  return [m[1], Object.fromEntries(shown.map((name, i) => [name, written[i]]))];
}));
const plan = readFileSync(new URL("../../src/cgarchi/docs/gothic_church_plan.md", import.meta.url), "utf8");
for (const [model, title] of [["elance", "Second modèle"], ["soissons", "Modèle Soissons"], ["longpont", "Modèle Longpont"], ["braisne", "Modèle Braisne"]]) {
  const [, planned] = new RegExp(`^\\*\\*${title}\\*\\*.*?\`([^\`]+)\``, "m").exec(plan);
  assert.deepEqual(Object.entries(MODELS[model]).map(([key, value]) => `${LABELS[key].grammar}=${values[key]?.[value] ?? value}`).sort(), planned.split(" ").sort(), `${title}, valeurs du plan`);
}
for (const key of KEPT) assert.ok(defaults.some((p) => p.id === key), key);
set({ "Roof slope": 1.7 });
assert.equal(modelOf(read(), defaults), "personnalise");

set(modelValues("courant", defaults));
set({ "Triforium floor level": 0.45 });
assert.equal(Module.meshData(id).nf, 0);
assert.equal(frenchRefusal(Module.shapeError(id)),
  "la voûte du bas-côté monte plus haut que le sol du triforium : monter « Sol du triforium (× hauteur) », ou baisser « Chapiteaux des grandes arcades (× hauteur) ».");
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
