// Contrôle des modèles des pages romanes et de la petite église gothique (maker/web/js/church_models.js) contre le catalogue, les grammaires, le plan et le module.
//
// Usage : node cgwasm/tools/check_church_models.mjs <répertoire de maker.js>
//
//   - tables : premier modèle `defaut`, sans valeur autre que les défauts, et sans cote s'il n'est pas un édifice ; région et titre
//     partout ; chaque réglage nommé existe, n'est pas un réglage gardé,
//     a une valeur de son domaine, au catalogue et dans la grammaire ; une cote nomme ce qui la donne, et peut être le défaut ; une
//     valeur sans cote ne l'est jamais ; les réglages dits repris d'un autre édifice sont exactement ceux qui n'ont ni cote, ni liberté ;
//   - plan (regional_churches_plan.md, lot R1d) : mêmes titre, région et planche, défauts compris, et mêmes valeurs, sous les noms de la
//     grammaire ;
//   - module : chaque modèle est admis, non vide, fermé et orienté ; il est reconnu, un réglage changé le rend « personnalisé » ; les
//     réglages gardés, chacun changé, restent ; le sommet est au faîte annoncé, à la hauteur de pignon de la page près ; le modèle par défaut redonne le maillage d'une forme neuve, dont les défauts sont ceux de la grammaire ;
//   - refus (refusals.js) : chaque contrainte d'une grammaire traduite a son texte, qui ne change que les accents et le nom des réglages ;
//   - réglage sans cote (`adapted`) : refusé à son défaut, et refusé 0,1 m plus près de lui ;
//   - pages : la liste est dans chaque page, dont le script la monte ; l'adresse ?modele=... choisit le modèle, sur une page simulée ;
//     chaque carte d'église de l'accueil dit sa région.
//
// Chaque détecteur est d'abord appliqué à des tables altérées, qu'il doit refuser. Les cotes ne sont pas comparées aux sources, qui ne
// sont pas dans le dépôt, et la page affichée n'est pas vue ici. Page gothique : check_gothic_church_page.mjs. Code 1 au moindre écart.

import { readFileSync } from "node:fs";
import path from "node:path";
import { pathToFileURL } from "node:url";
import { askedModel, CHURCHES, CUSTOM, modelNote, modelOf, modelValues, ownValues } from "../../maker/web/js/church_models.js";
import { mountModelList } from "../../maker/web/js/model_list.js";
import { frenchRefusal, REFUSALS } from "../../maker/web/js/refusals.js";
import { stlFailures } from "./print_export.mjs";

const dir = process.argv[2];
if (!dir) { process.stderr.write("usage : node check_church_models.mjs <répertoire de maker.js>\n"); process.exit(2); }
const { default: createMakerModule } = await import(pathToFileURL(path.resolve(dir, "maker.js")).href);
const bytes = readFileSync(path.resolve(dir, "maker.wasm"));
const Module = await new Promise((resolve, reject) => {
  createMakerModule({ instantiateWasm(imports, done) { WebAssembly.instantiate(bytes, imports).then((r) => done(r.instance, r.module)).catch(reject); return {}; } }).then(resolve, reject);
});

const text = (file) => readFileSync(new URL(`../../${file}`, import.meta.url), "utf8");
const plan = text("src/cgarchi/docs/regional_churches_plan.md"), home = text("maker/web/index.html");
const PAGES = { church: "Rurale", basilica: "Basilique", vaulted: "Voûtée", provence: "Provençale", church_small_gothic: "Petite gothique" };   // page -> son nom dans le tableau du plan
// Page -> nom de ses fichiers, grammar_<nom>.grammar et parameterized_<nom>.cpp.
const fileOf = (page) => (page === "church_small_gothic" ? "gothic_small_church" : `romanesque_${page}`);
// Réglages gardés attendus de chaque page, et une valeur de chacun autre que son défaut ; null : l'autre des deux choix.
const KEPT = { Bays: 3, "Door leaves": 1, Glazing: null, Bells: 1, Segments: 64, Materials: 1 };
const FINISHES = ["Door leaves", "Glazing", "Segments", "Materials"];
const FREE = { church: ["Bays", "Bells", ...FINISHES], basilica: FINISHES, vaulted: ["Bays", "Bells", ...FINISHES], provence: FINISHES, church_small_gothic: FINISHES };
const close = (a, b) => Math.abs(a - b) < 1e-5;

// Réglages de la grammaire : nom -> domaine et défaut.
function grammarParams(page) {
  const number = String.raw`-?[\d.]+?`, found = {};
  for (const [, name, domain, value] of text(`src/cgarchi/data/grammar_${fileOf(page)}.grammar`).matchAll(/^param (\w+) (.*?) = (\S+)/gm)) {
    const range = new RegExp(`^(int|real) (${number})\\.\\.(${number})(?: m)?$`).exec(domain), choices = /^enum \{ (.*) \}$/.exec(domain);
    found[name] = range ? { int: range[1] === "int", min: Number(range[2]), max: Number(range[3]), value: Number(value) } : { choices: choices[1].split(", "), value };
  }
  return found;
}

// Identifiant du catalogue -> nom de la grammaire, et choix -> nom de la grammaire, lus dans la forme C++.
function grammarNames(page) {
  const source = text(`src/cgarchi/parameterized_${fileOf(page)}.cpp`);
  const lists = Object.fromEntries([...source.matchAll(/^const std::vector<Choice> (k\w+) = \{(.*)\};/gm)]
    .map(([, list, body]) => [list, Object.fromEntries([...body.matchAll(/\{"([^"]+)", "(\w+)"\}/g)].map((m) => [m[1], m[2]]))]));
  return Object.fromEntries([...source.matchAll(/^\t+\{"([^"]+)", "(\w+)", &S::\w+, (k\w+)?/gm)].map(([, id, name, list]) => [id, { name, choices: lists[list] }]));
}

// Défauts des tables d'une page ; `defaults` : getParams d'une forme neuve.
function tableFailures(page, church, defaults, params, names) {
  const failures = [], models = Object.entries(church.models), add = (model, message) => failures.push(`${page}, ${model} : ${message}`);
  const first = models[0][1], usual = (id) => { const p = defaults.find((q) => q.id === id); return p?.type === "enum" ? p.choices[p.value] : p?.value; };
  const same = ([id, value]) => (typeof value === "string" ? usual(id) === value : close(usual(id), value));
  if (models[0][0] !== "defaut" || first.adapted || (!first.origin && first.sourced) || !Object.entries(ownValues(first)).every(same))
    add("defaut", "premier modèle, sans valeur propre, attendu");
  if (new Set(models.map(([, m]) => m.title)).size !== models.length) add("liste", "titres en double");
  for (const [name, model] of models) {
    if (!model.title || !model.region) add(name, "titre ou région absents");
    if (name === CUSTOM) add(name, "nom réservé");
    if (name === "defaut" && !model.origin) continue;
    if (!model.origin || !model.gaps) add(name, "origine ou écarts absents");
    if (![1, 2].includes(model.ridge?.length)) add(name, "faîte absent");
    const rest = defaults.map((p) => p.id).filter((id) => !church.free.includes(id) && !(id in ownValues(model))).sort().join(", ");
    if (name !== "defaut" && first.origin && (model.borrowed ?? []).toSorted().join(", ") !== rest) add(name, `réglages repris autres que ceux sans cote, ${rest}`);
    if (model.borrowed && !first.origin) add(name, "réglages repris d'un modèle qui n'est pas un édifice");
    for (const [id, [, from] = []] of Object.entries(model.sourced ?? {})) {
      if (!from) add(name, `${id} sans ce qui donne sa cote`);
      else if (/\[(?![MDC]\] \S)|.\[/.test(from)) add(name, `${id} : marque inconnue ou mal placée, ${from}`);
      if (id in (model.adapted ?? {})) add(name, `${id} à la fois coté et sans cote`);
    }
    for (const [id, value] of Object.entries(ownValues(model))) {
      const p = defaults.find((q) => q.id === id), known = names[id], g = params[known?.name];
      if (!p) { add(name, `réglage inconnu, ${id}`); continue; }
      if (church.free.includes(id)) { add(name, `${id} est un réglage gardé`); continue; }
      if (!g) { add(name, `${id} sans nom de la grammaire`); continue; }
      if (p.type === "enum") {
        if (!p.choices.includes(value) || !g.choices.includes(known.choices?.[value])) add(name, `${id}=${value} hors des choix`);
      } else if (typeof value !== "number" || (p.type === "int" && !Number.isInteger(value)) || !(value >= Math.max(p.min, g.min) - 1e-6 && value <= Math.min(p.max, g.max) + 1e-6))
        add(name, `${id}=${value} hors du domaine ${g.min}..${g.max}`);
      else if (id in (model.adapted ?? {}) && close(p.value, value)) add(name, `${id}=${value} est le défaut`);
    }
  }
  return failures;
}

// Tableau du plan : ligne de la page qui a la clef du modèle entre accents graves ; titre, région, planche, puis réglages.
function planFailures(page, church, names, document) {
  const failures = [];
  for (const [name, model] of Object.entries(church.models)) {
    const row = document.split(/\r?\n/).filter((l) => l.startsWith(`| ${PAGES[page]} |`)).map((l) => l.split("|").map((c) => c.trim()))
      .find((cells) => cells[2].endsWith(`(\`${name}\`)`));
    const written = (values) => Object.entries(values).map(([id, v]) => `${names[id]?.name}=${typeof v === "string" ? names[id]?.choices?.[v] : v}`).sort().join(" ");
    const sorted = (s) => s.replace(/[`—]/g, "").split(" ").sort().join(" ");
    if (!row) { failures.push(`${page}, ${name} : absent du plan`); continue; }
    for (const [what, seen, expected] of [["titre", `${model.title} (\`${name}\`)`, row[2]], ["région", model.region, row[3]], ["planche", model.origin ?? "—", row[4]]])
      if (seen !== expected) failures.push(`${page}, ${name} : ${what} autre que dans le plan, ${seen}`);
    if (sorted(row[5]) !== written(ownValues({ sourced: model.sourced })) || sorted(row[6]) !== written(model.adapted ?? {}))
      failures.push(`${page}, ${name} : valeurs autres que celles du plan`);
  }
  return failures;
}

// Note d'un modèle : chaque réglage marqué (mesuré, déduit, par convention) y est nommé, et un faîte sans cote y est dit.
function noteFailures(page, church, noteOf = (c, name) => modelNote(c, name, name)) {
  const failures = [];
  for (const [name, model] of Object.entries(church.models)) {
    const note = noteOf(church, name);
    if (note.region !== `Région : ${model.region}`) failures.push(`${page}, ${name} : texte sans région`);
    if (note.text.includes("undefined") || /\s: [.,]/.test(note.text)) failures.push(`${page}, ${name} : texte incomplet, ${note.text}`);
    for (const [id, [, from]] of Object.entries(model.sourced ?? {}))
      if (from.startsWith("[") && !note.text.includes(`(${id})`)) failures.push(`${page}, ${name} : ${id} absent de la note`);
    if (model.ridge?.length === 1 && !note.text.includes("sans cote")) failures.push(`${page}, ${name} : faîte sans cote non dit`);
  }
  return failures;
}

const set = (id, values) => { for (const [key, value] of Object.entries(values)) if (!Module.setParam(id, key, value)) throw new Error(`réglage refusé, ${key}`); };
const read = (id) => JSON.parse(Module.getParams(id));
const meshOf = (id) => { const m = Module.meshData(id); return Buffer.concat([m.positions, m.indices].map((a) => Buffer.from(a.slice().buffer))); };

const TILE = /tuile|lauze/;
// Faîte : point le plus haut de la couverture, et non du pignon qui la dépasse ; sans tuile, du modèle entier.
const ridgeOf = (id) => {
  const { positions, indices, groups, materials } = Module.meshDataCreased(id, 22), roof = groups.filter((g) => TILE.test(materials[g.material].name));
  let top = -Infinity;
  for (const { start, count } of roof.length ? roof : [{ start: 0, count: indices.length }])
    for (let i = start; i < start + count; ++i) top = Math.max(top, positions[3 * indices[i] + 2]);
  return top;
};

// Réglages gardés par une page, comparés à ceux qu'attend le contrôle.
const freeFailures = (page, free) => [...FREE[page].filter((id) => !free.includes(id)).map((id) => `${page}, réglages gardés : ${id} manque`),
  ...free.filter((id) => !FREE[page].includes(id)).map((id) => `${page}, réglages gardés : ${id} en trop`)];

// Page et script d'une église : la liste y est, et le script la monte avec la table de la page.
function pageFailures(page, html, script) {
  const failures = [];
  if (!html.includes('<select id="model"></select>') || !html.includes('id="modelRegion"') || !html.includes('id="modelNote"')) failures.push(`${page}.html : liste de modèles absente`);
  if (!new RegExp(`^const CHURCH = CHURCHES\\.${page};`, "m").test(script) || !/^\s*mountModelList\(ctx, id, CHURCH\);/m.test(script))
    failures.push(`${page}.js : liste de modèles non montée`);
  if (page in REFUSALS && (!script.includes(`refusalOf("${page}")`) || !script.includes("frenchRefusal(error)") || !/mountPrintExport\(ctx, \{ frenchRefusal[ ,]/.test(script)))
    failures.push(`${page}.js : refus non traduits`);
  return failures;
}

// Lecture de l'adresse, seule.
function askedFailures(page, church, ask) {
  const wrong = (search, expected) => (ask(church, search) === expected ? [] : [`${page}, adresse « ${search} » : ${ask(church, search)}, attendu ${expected}`]);
  return [...Object.keys(church.models).flatMap((name) => wrong(`?modele=${name}&Bays=4`, name)),
    ...["", "?Bays=4", "?modele=", "?modele=inconnu", "?modele=constructor"].flatMap((search) => wrong(search, null))];
}

// Liste montée sur une page simulée : pour chaque adresse, le modèle de la forme, de la liste et de la région affichée.
function mountFailures(page, church, mount) {
  const failures = [];
  for (const name of Object.keys(church.models)) {
    const id = Module.createShape(church.shape), defaults = read(id), shown = [];
    const elements = Object.fromEntries(["model", "modelRegion", "modelNote"].map((key) => [key, { options: [], add(o) { this.options.push(o); }, addEventListener() {} }]));
    Object.assign(globalThis, { document: { getElementById: (key) => elements[key] }, location: { search: `?modele=${name}` }, Option: class { constructor(label, value) { Object.assign(this, { label, value }); } } });
    mount({ Module, onShapeShown: (f) => shown.push(f), setShape() {} }, id, church);
    for (const f of shown) f(id);
    if (modelOf(church, read(id), defaults) !== name || elements.model.value !== name || elements.modelRegion.textContent !== `Région : ${church.models[name].region}` ||
        elements.model.options.length !== Object.keys(church.models).length + 1) failures.push(`${page}, page ouverte par ?modele=${name} : modèle non appliqué`);
    Module.destroyShape(id);
  }
  return failures;
}

// Défauts des modèles d'une page une fois construits. `built` reçoit les triangles de chacun.
function buildFailures(page, church, built = {}) {
  const id = Module.createShape(church.shape), defaults = read(id), start = meshOf(id), failures = [];
  const add = (model, message) => failures.push(`${page}, ${model} : ${message}`);
  const kept = Object.fromEntries(defaults.filter((p) => FREE[page].includes(p.id)).map((p) => [p.id, KEPT[p.id] ?? 1 - p.value]));
  for (const p of defaults) if (kept[p.id] === p.value) add("liste", `réglage gardé essayé à son défaut, ${p.id}`);
  for (const [name, model] of Object.entries(church.models)) {
    const values = modelValues(church, name, defaults);
    set(id, values);
    built[name] = Module.meshData(id).nf;
    if (built[name] === 0 || Module.shapeError(id)) { add(name, `refusé, ${Module.shapeError(id)}`); continue; }
    const top = ridgeOf(id);
    if (model.ridge && Math.abs(top - model.ridge[0]) > 0.06) add(name, `faîte à ${top.toFixed(2)} m, annoncé à ${model.ridge[0]}`);
    const stl = Module.exportPrint(id, "x", "stl", "aucun", 100, 0.2);
    failures.push(...(stl.refused ? [`${page}, ${name} : STL refusé, ${stl.refused}`] : stlFailures(`${page}, ${name}`, stl.bytes, stl.triangles, stl.extentMm)));
    if (modelOf(church, read(id), defaults) !== name) add(name, `reconnu comme ${modelOf(church, read(id), defaults)}`);

    set(id, kept);
    const now = read(id);
    set(id, modelValues(church, name, defaults));
    if (JSON.stringify(read(id)) !== JSON.stringify(now) || modelOf(church, now, defaults) !== name) add(name, "réglages gardés changés, ou modèle perdu avec eux");
    const slope = now.find((p) => p.id === "Roof slope").value;
    set(id, { "Roof slope": slope + 0.01 });
    if (modelOf(church, read(id), defaults) !== CUSTOM) add(name, "encore reconnu, un réglage changé");
    set(id, { "Roof slope": values["Roof slope"], ...Object.fromEntries(defaults.filter((p) => p.id in kept).map((p) => [p.id, p.value])) });

    for (const [key, value] of Object.entries(model.adapted ?? {})) {
      const usual = defaults.find((p) => p.id === key).value, nearer = value + Math.sign(usual - value) * 0.1;
      for (const [tried, label] of [[usual, "admis à son défaut"], [nearer, `admis à ${nearer.toFixed(1)}, plus près de son défaut`]]) {
        set(id, { [key]: tried });
        if (Module.meshData(id).nf !== 0) add(name, `${key} sans cote, ${label}`);
      }
      set(id, { [key]: value });
    }
  }
  set(id, modelValues(church, "defaut", defaults));
  if (!meshOf(id).equals(start)) add("defaut", "maillage autre que celui d'une forme neuve");
  Module.destroyShape(id);
  const fresh = Module.createShape(church.shape);
  if (JSON.stringify(read(fresh)) !== JSON.stringify(defaults)) add("defaut", "défauts de la forme changés par un modèle");
  Module.destroyShape(fresh);
  return failures;
}

// Accueil : cartes des groupes d'églises, avec leur région ; `pages` : page -> région attendue.
function homeFailures(html, pages) {
  const failures = [];
  const groups = ["romanes", "gothiques"].map((id) => new RegExp(`<section aria-labelledby="${id}">.*?</section>`, "s").exec(html)?.[0] ?? "");
  const cards = groups.flatMap((g) => [...g.matchAll(/<a class="card" href="\.\/(\w+)\.html">(.*?)<\/a>/gs)]);
  for (const [, page, card] of cards) if (!/<p class="region">Région : [^<]{4,}<\/p>/.test(card)) failures.push(`accueil, ${page} : carte sans région`);
  for (const [page, region] of Object.entries(pages)) {
    const card = cards.find((c) => c[1] === page)?.[2];
    if (!card?.includes(`<p class="region">Région : ${region}</p>`)) failures.push(`accueil, ${page} : carte absente des groupes d'églises, ou région autre que ${region}`);
  }
  if (!cards.some((c) => c[1] === "church_gothic")) failures.push("accueil, church_gothic : carte absente des groupes d'églises");
  return failures;
}

// Textes des refus d'une page : les contraintes de sa grammaire, aux accents et aux noms des réglages près. `names` : grammarNames.
const plain = (s) => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/’/g, "'").replace(/œ/g, "oe");
function refusalFailures(page, { motives, settings }, names) {
  const failures = [], grammar = text(`src/cgarchi/data/grammar_${fileOf(page)}.grammar`);
  const required = [...grammar.matchAll(/^require .* "([^"]+)"$/gm)].map((m) => m[1]);
  for (const motive of required) if (!motives.some((m) => plain(m) === motive)) failures.push(`${page}, refus sans texte français, ${motive}`);
  for (const motive of motives) if (!required.includes(plain(motive))) failures.push(`${page}, texte français sans contrainte, ${motive}`);
  if (required.length !== [...grammar.matchAll(/^require /gm)].length || !required.length) failures.push(`${page} : contraintes mal lues`);
  const known = Object.fromEntries(Object.entries(names).flatMap(([id, { name, choices }]) => [[name, id], ...Object.entries(choices ?? {}).map(([shown, value]) => [value, shown])]));
  for (const [name, id] of Object.entries(settings)) if (known[name] !== id) failures.push(`${page}, refus : ${name} nommé ${id}, et non ${known[name]}`);
  for (const motive of required) {
    const shown = frenchRefusal(`contrainte (x) : embedded:x.grammar, l. 1 : ${motive}`, { motives, settings });
    const named = [...motive.matchAll(/\([^)]*\)|\b\w+ = \w+/g)].flatMap((m) => m[0].match(/[A-Za-z]+/g));
    for (const name of named) if (!shown.includes(known[name] ?? "\0")) failures.push(`${page}, refus : ${name} non traduit, ${shown}`);
    if (/grammar|l\. \d/.test(shown) || !/^\p{Lu}.*\.$/u.test(shown)) failures.push(`${page}, refus mal écrit, ${shown}`);
  }
  return failures;
}

const failures = [], counts = [];
const context = Object.fromEntries(Object.entries(CHURCHES).map(([page, church]) => {
  const id = Module.createShape(church.shape), defaults = read(id);
  Module.destroyShape(id);
  return [page, { defaults, params: grammarParams(page), names: grammarNames(page) }];
}));
const regions = Object.fromEntries(Object.entries(CHURCHES).map(([page, church]) => [page, church.models.defaut.region]));

// Cas négatifs : une copie des tables, altérée, doit être refusée pour le motif attendu.
const vaulted = (change) => { const copy = structuredClone(CHURCHES.vaulted); change(copy.models["saint-nazaire"], copy); return copy; };
const basilica = (change) => { const copy = structuredClone(CHURCHES.basilica); change(copy.models["santi-apostoli"], copy); return copy; };
const judge = (church, page = "vaulted") => tableFailures(page, church, context[page].defaults, context[page].params, context[page].names);
const provence = (change) => { const copy = structuredClone(CHURCHES.provence); change(copy.models.montmajour, copy); return copy; };
const small = (change) => { const copy = structuredClone(CHURCHES.church_small_gothic); change(copy.models.defaut, copy); return copy; };
const refusals = (change, page = "provence") => { const copy = structuredClone(REFUSALS[page]); change(copy); return refusalFailures(page, copy, context[page].names); };
const planOf = (change) => planFailures("vaulted", vaulted(change), context.vaulted.names, plan);
const htmlOf = (page) => text(`maker/web/${page}.html`), scriptOf = (page) => text(`maker/web/js/pages/${page}.js`);
const openStl = () => {
  const id = Module.createShape(CHURCHES.church.shape), stl = Module.exportPrint(id, "x", "stl", "aucun", 100, 0.2), copy = stl.bytes.slice();
  Module.destroyShape(id);
  new DataView(copy.buffer).setFloat32(84 + 12, 1234, true);
  return stlFailures("altéré", copy, stl.triangles, stl.extentMm);
};
const NEGATIVE = [
  ["réglage inconnu", /réglage inconnu, Nave breadth/, () => judge(vaulted((m) => { m.sourced["Nave breadth"] = [6, "x"]; }))],
  ["valeur hors domaine", /Nave width=11 hors du domaine 3\.\.10/, () => judge(vaulted((m) => { m.sourced["Nave width"][0] = 11; }))],
  ["entier à virgule", /Apse windows=1\.5 hors du domaine/, () => judge(vaulted((m) => { m.sourced["Apse windows"] = [1.5, "x"]; }))],
  ["choix inconnu", /Facade=Bare hors des choix/, () => judge(vaulted((m) => { m.sourced.Facade[0] = "Bare"; }))],
  ["réglage gardé", /Bays est un réglage gardé/, () => judge(vaulted((m) => { m.sourced.Bays = [6, "x"]; }))],
  ["valeur sans cote, égale au défaut", /Window width=0\.8 est le défaut/, () => judge(vaulted((m) => { m.adapted["Window width"] = 0.8; }))],
  ["cote sans provenance", /Aisle width sans ce qui donne sa cote/, () => judge(vaulted((m) => { m.sourced["Aisle width"] = [2.9]; }))],
  ["région absente", /titre ou région absents/, () => judge(vaulted((m) => { m.region = ""; }))],
  ["écarts tus", /origine ou écarts absents/, () => judge(vaulted((m) => { m.gaps = ""; }))],
  ["valeur donnée au modèle par défaut", /premier modèle, sans valeur propre/, () => judge(vaulted((m, c) => { c.models.defaut.sourced = { "Nave width": [6, "x"] }; }))],
  ["valeur autre que celle du plan", /valeurs autres que celles du plan/, () => planFailures("vaulted", vaulted((m) => { m.sourced["Nave width"][0] = 7.2; }), context.vaulted.names, plan)],
  ["région autre que celle du plan", /saint-nazaire : région autre que dans le plan, Bretagne/, () => planOf((m) => { m.region = "Bretagne"; })],
  ["région par défaut autre que celle du plan", /defaut : région autre que dans le plan, Bretagne/, () => planOf((m, c) => { c.models.defaut.region = "Bretagne"; })],
  ["titre autre que celui du plan", /titre autre que dans le plan, Saint-Nazaire, Béziers/, () => planOf((m) => { m.title = "Saint-Nazaire, Béziers"; })],
  ["planche autre que celle du plan", /planche autre que dans le plan, Dehio et Bezold, pl\. 123/, () => planOf((m) => { m.origin = "Dehio et Bezold, pl. 123"; })],
  ...Object.keys(KEPT).map((id) => [`${id} non gardé`, new RegExp(`${id} manque`), () => freeFailures("vaulted", FREE.vaulted.filter((f) => f !== id))]),
  ["réglage gardé en trop", /Nave width en trop/, () => freeFailures("vaulted", [...FREE.vaulted, "Nave width"])],
  ["travées gardées en Provence", /provence, réglages gardés : Bays en trop/, () => freeFailures("provence", ["Bays", ...FINISHES])],
  ["travées gardées à la basilique", /basilica, réglages gardés : Bays en trop/, () => freeFailures("basilica", ["Bays", ...FINISHES])],
  ["marque inconnue", /Nave width : marque inconnue ou mal placée, \[X\]/, () => judge(basilica((m) => { m.sourced["Nave width"][1] = "[X] plan"; }), "basilica")],
  ["marque mal placée", /Nave width : marque inconnue ou mal placée, plan \[M\]/, () => judge(basilica((m) => { m.sourced["Nave width"][1] = "plan [M]"; }), "basilica")],
  ["cote mesurée tue par la note", /santi-apostoli : Pier width absent de la note/, () => noteFailures("basilica", CHURCHES.basilica, (church, name) => ({ ...modelNote(church, name, name), text: modelNote(church, name, name).text.replaceAll("(Pier width)", "") }))],
  ["faîte sans cote tu", /paulinzella : faîte sans cote non dit/, () => noteFailures("basilica", CHURCHES.basilica, (church, name) => ({ ...modelNote(church, name, name), text: modelNote(church, name, name).text.replace(", sans cote", "") }))],
  ["refus de la basilique sans texte", /basilica, refus sans texte français, colonnes trop courtes/, () => refusals((r) => { r.motives = r.motives.filter((m) => !m.startsWith("colonnes trop courtes")); }, "basilica")],
  ["refus de la basilique au choix mal nommé", /piles nommé Columns/, () => refusals((r) => { r.settings.piles = "Columns"; }, "basilica")],
  ["page sans refus en français", /basilica\.js : refus non traduits/, () => pageFailures("basilica", htmlOf("basilica"), scriptOf("basilica").replace('refusalOf("basilica")', 'refusalOf("provence")'))],
  ["cote du premier modèle autre que le défaut", /premier modèle, sans valeur propre/, () => judge(provence((m, c) => { c.models.defaut.sourced["Nave width"][0] = 6; }), "provence")],
  ["cote du premier modèle, sans origine", /premier modèle, sans valeur propre/, () => judge(provence((m, c) => { c.models.defaut.origin = ""; }), "provence")],
  ["écarts du premier modèle tus", /provence, defaut : origine ou écarts absents/, () => judge(provence((m, c) => { c.models.defaut.gaps = ""; }), "provence")],
  ["réglage repris tu", /montmajour : réglages repris autres que ceux sans cote/, () => judge(provence((m) => { m.borrowed.pop(); }), "provence")],
  ["cote dite reprise", /montmajour : réglages repris autres que ceux sans cote/, () => judge(provence((m) => { m.borrowed.push("Nave width"); }), "provence")],
  ["abside de Montmajour non déduite", /montmajour : valeurs autres que celles du plan/, () => planFailures("provence", provence((m) => { m.sourced["Apse diameter"][0] = 4.7; }), context.provence.names, plan)],
  ["pignon pris pour le faîte", /montmajour : faîte à 17\.5\d? m, annoncé à 17\.9/, () => buildFailures("provence", provence((m) => { m.ridge[0] = 17.9; }))],
  ["carte de Provence absente", /provence : carte absente/, () => homeFailures(home.replace("provence.html", "provence2.html"), regions)],
  ["petite église gothique, cote autre que le défaut", /premier modèle, sans valeur propre/, () => judge(small((m) => { m.sourced["Choir length"][0] = 6.3; }), "church_small_gothic")],
  ["petite église gothique, faîte faux", /church_small_gothic, defaut : faîte à 14\.80 m, annoncé à 14\.98/, () => buildFailures("church_small_gothic", small((m) => { m.ridge[0] = 14.98; }))],
  ["petite église gothique, refus sans texte", /refus sans texte français, triforium trop bas/, () => refusals((r) => { r.motives = r.motives.filter((m) => !m.startsWith("triforium trop bas")); }, "church_small_gothic")],
  ["refus sans texte", /refus sans texte français, voute plus basse/, () => refusals((r) => { r.motives = r.motives.filter((m) => !m.startsWith("voûte plus basse")); })],
  ["refus au sens changé", /texte français sans contrainte, voûte plus haute/, () => refusals((r) => { r.motives = r.motives.map((m) => m.replace("voûte plus basse", "voûte plus haute")); })],
  ["refus au réglage mal nommé", /clef nommé Ridge height/, () => refusals((r) => { r.settings.clef = "Ridge height"; })],
  ["refus au réglage non nommé", /clef non traduit/, () => refusals((r) => { delete r.settings.clef; })],
  ["faîte faux", /santi-apostoli : faîte à 13\.9\d m, annoncé à 13\.6/, () => buildFailures("basilica", basilica((m) => { m.ridge[0] = 13.6; }))],
  ["liste non montée", /vaulted\.js : liste de modèles non montée/, () => pageFailures("vaulted", htmlOf("vaulted"), scriptOf("vaulted").replace(/^(\s*)mountModelList\(/m, "$1// mountModelList("))],
  ["liste montée avec la table d'une autre page", /vaulted\.js : liste de modèles non montée/, () => pageFailures("vaulted", htmlOf("vaulted"), scriptOf("vaulted").replace("CHURCHES.vaulted", "CHURCHES.basilica"))],
  ["adresse non lue", /adresse « \?modele=saint-nazaire/, () => askedFailures("vaulted", CHURCHES.vaulted, () => null)],
  ["adresse lue sans contrôle", /adresse « \?modele=inconnu/, () => askedFailures("vaulted", CHURCHES.vaulted, (church, search) => new URLSearchParams(search).get("modele"))],
  ["adresse lue, modèle non appliqué", /\?modele=santi-apostoli : modèle non appliqué/, () => mountFailures("basilica", CHURCHES.basilica, (ctx, id, church) => {
    mountModelList({ ...ctx, Module: { ...ctx.Module, getParams: Module.getParams, setParam() {} } }, id, church);
  })],
  ["modèle absent du plan", /absent du plan/, () => planFailures("vaulted", vaulted((m, c) => { c.models.neuf = m; }), context.vaulted.names, plan)],
  ["modèle refusé", /refusé, contrainte \(appuiHaut|refusé, contrainte \(hauteur\)/, () => buildFailures("basilica", basilica((m) => { m.sourced["Clerestory sill"][0] = 8.9; }))],
  ["valeur sans cote, non nécessaire", /Aisle window sill sans cote, admis à son défaut/, () => buildFailures("basilica", basilica((m) => { m.adapted = { "Aisle window sill": 4 }; }))],
  ["valeur sans cote, loin du défaut", /Aisle window sill sans cote, admis à 4\.9/, () => buildFailures("vaulted", vaulted((m) => { m.adapted["Aisle window sill"] = 4.8; }))],
  ["deux modèles confondus", /copie : reconnu comme santi-apostoli/, () => buildFailures("basilica", basilica((m, c) => { c.models.copie = { ...m }; }))],
  ["maillage ouvert", /arêtes ouvertes/, openStl],
  ["carte sans région", /basilica : carte sans région/, () => homeFailures(home.replace(/(basilica\.html">.*?)<p class="region">.*?<\/p>/s, "$1"), regions)],
  ["région fausse", /vaulted : carte absente des groupes d'églises, ou région/, () => homeFailures(home.replace("Région : Poitou", "Région : Anjou"), regions)],
];
for (const [label, motif, run] of NEGATIVE) {
  const found = run();
  if (!found.some((f) => motif.test(f))) failures.push(`cas négatif non vu, ${label} : ${found.join(" ; ") || "rien"}`);
}

for (const [page, church] of Object.entries(CHURCHES)) {
  const { defaults, params, names } = context[page], built = {};
  failures.push(...tableFailures(page, church, defaults, params, names), ...planFailures(page, church, names, plan), ...buildFailures(page, church, built));
  if (page in REFUSALS) failures.push(...refusalFailures(page, REFUSALS[page], names));
  for (const key of ["Bays", "Segments", "Materials"]) if (!defaults.some((p) => p.id === key)) failures.push(`${page} : réglage gardé absent, ${key}`);
  let compared = 0;
  for (const [id, { name, choices }] of Object.entries(names)) {
    const p = defaults.find((q) => q.id === id), g = params[name];
    compared++;
    if (!p || !g || (g.choices ? choices?.[p.choices[p.value]] !== g.value : !close(p.value, g.value))) failures.push(`${page} : défaut de ${id} autre que celui de la grammaire`);
  }
  if (compared < 19) failures.push(`${page} : ${compared} défauts comparés seulement`);
  failures.push(...pageFailures(page, htmlOf(page), scriptOf(page)), ...askedFailures(page, church, askedModel), ...mountFailures(page, church, mountModelList));
  failures.push(...noteFailures(page, church));
  if (!modelNote(church, CUSTOM, "defaut").text.startsWith("Réglages modifiés")) failures.push(`${page} : texte du modèle personnalisé`);
  counts.push(...Object.entries(built).map(([name, faces]) => `${page}/${name} ${faces}`));
}
failures.push(...Object.entries(CHURCHES).flatMap(([page, church]) => freeFailures(page, church.free)), ...homeFailures(home, regions));

for (const f of failures) process.stderr.write(`ÉCHEC : ${f}\n`);
if (failures.length) process.exit(1);
console.log(`check_church_models : ${NEGATIVE.length} cas négatifs vus ; triangles : ${counts.join(", ")}`);
