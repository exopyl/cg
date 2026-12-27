// Écrit shapes.json : le catalogue des formes du module maker et leurs paramètres.
//
// Usage : node cgwasm/tools/shapes_json.mjs <répertoire de maker.js> <fichier de sortie> [--version X]
//
// Sortie : { schema: "maker-shapes/v1", version, shapes: [{ name, category, group, params }] }.
// `params` est la sortie de getParams d'une forme neuve, `value` étant nommé
// `default`. Le document est déterministe : ordre du catalogue, aucune date.
// Sans --version, `version` vaut "0.0.0-dev".
//
// listShapes ne rend pas la catégorie : elle se déduit en interrogeant chaque
// catégorie de CATEGORIES. Une forme qui n'est dans aucune, ou dans plusieurs,
// est un échec : une catégorie ajoutée côté C++ doit être ajoutée ici et dans
// MakerShapeCategory (cgwasm/package/maker.d.ts).
//
// Aucun maillage n'est demandé au module (ni meshData, ni regenerate).
//
// Codes de sortie : 0 succès, 1 module ou catalogue fautif (aucun fichier
// écrit), 2 usage.

import { readFileSync, writeFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import path from "node:path";
import { paramIdFailures } from "./param_ids.mjs";

const SCHEMA = "maker-shapes/v1";
const CATEGORIES = ["parametric", "gothic", "classical", "romanesque"];

function usage(message) {
  process.stderr.write(`${message}\n`);
  process.stderr.write("usage : node shapes_json.mjs <répertoire de maker.js> <fichier de sortie> [--version X]\n");
  process.exit(2);
}

function parseArgs(argv) {
  const positional = [];
  let version = "0.0.0-dev";
  for (let i = 0; i < argv.length; i += 1) {
    if (argv[i] === "--version") {
      i += 1;
      if (!argv[i] || argv[i].startsWith("--")) usage("--version attend une valeur");
      version = argv[i];
    } else if (argv[i].startsWith("--")) {
      usage(`option inconnue : ${argv[i]}`);
    } else {
      positional.push(argv[i]);
    }
  }
  if (positional.length !== 2) usage(`deux arguments attendus, ${positional.length} reçu(s)`);
  return { webDir: positional[0], outFile: positional[1], version };
}

// Le module est construit avec -sENVIRONMENT=web,worker : sous Node, il ne sait
// pas lire maker.wasm et reçoit l'instance par `instantiateWasm`.
async function loadModule(webDir) {
  const { default: createMakerModule } = await import(pathToFileURL(path.resolve(webDir, "maker.js")).href);
  const bytes = readFileSync(path.resolve(webDir, "maker.wasm"));
  return new Promise((resolve, reject) => {
    createMakerModule({
      instantiateWasm(imports, done) {
        WebAssembly.instantiate(bytes, imports)
          .then((r) => done(r.instance, r.module))
          .catch(reject);
        return {};
      },
    }).then(resolve, reject);
  });
}

function categoriesByName(Module) {
  const byName = new Map();
  for (const category of CATEGORIES) {
    for (const { name } of JSON.parse(Module.listShapes(category))) {
      byName.set(name, [...(byName.get(name) ?? []), category]);
    }
  }
  return byName;
}

function domainFailures(where, p) {
  switch (p.type) {
    case "int":
    case "float":
      if (![p.value, p.min, p.max].every(Number.isFinite)) return [`${where} : value, min ou max non numérique`];
      if (p.min > p.max) return [`${where} : min ${p.min} > max ${p.max}`];
      if (p.value < p.min || p.value > p.max) return [`${where} : défaut ${p.value} hors de [${p.min}, ${p.max}]`];
      return [];
    case "bool":
      return typeof p.value === "boolean" ? [] : [`${where} : value non booléenne`];
    case "string":
      return typeof p.value === "string" ? [] : [`${where} : value non textuelle`];
    case "enum":
      if (!Array.isArray(p.choices) || p.choices.length === 0) return [`${where} : enum sans choix`];
      if (!(Number.isInteger(p.value) && p.value >= 0 && p.value < p.choices.length)) {
        return [`${where} : défaut ${p.value} hors des ${p.choices.length} choix`];
      }
      return [];
    default:
      return [`${where} : type inconnu « ${p.type} »`];
  }
}

function describeShapes(Module) {
  const failures = [];
  const shapes = [];
  const catalog = JSON.parse(Module.listShapes(""));
  if (catalog.length === 0) failures.push("catalogue vide");
  if (new Set(catalog.map((e) => e.name)).size !== catalog.length) failures.push("catalogue : noms en double");

  const categories = categoriesByName(Module);
  for (const { name, group } of catalog) {
    const found = categories.get(name) ?? [];
    if (found.length !== 1) {
      failures.push(`${name} : une catégorie attendue parmi ${CATEGORIES.join(", ")}, trouvé [${found.join(", ")}]`);
    }

    const id = Module.createShape(name);
    if (id < 0) {
      failures.push(`${name} : createShape a rendu ${id}`);
      continue;
    }
    const params = JSON.parse(Module.getParams(id));
    Module.destroyShape(id);

    const idFailures = paramIdFailures(name, params);
    failures.push(...idFailures);
    if (idFailures.length !== 0) continue;
    for (const p of params) failures.push(...domainFailures(`${name} : « ${p.id} »`, p));

    shapes.push({
      name,
      category: found[0],
      group,
      params: params.map(({ id: paramId, name: label, type, value, ...domain }) => ({
        id: paramId,
        name: label,
        type,
        default: value,
        ...domain,
      })),
    });
  }
  return { shapes, failures };
}

const { webDir, outFile, version } = parseArgs(process.argv.slice(2));

let result;
try {
  result = describeShapes(await loadModule(webDir));
} catch (e) {
  process.stderr.write(`shapes_json : module inutilisable : ${e && e.stack ? e.stack : e}\n`);
  process.exit(1);
}
if (result.failures.length !== 0) {
  for (const f of result.failures) process.stderr.write(`ÉCHEC : ${f}\n`);
  process.exit(1);
}

writeFileSync(path.resolve(outFile), `${JSON.stringify({ schema: SCHEMA, version, shapes: result.shapes }, null, 2)}\n`);
process.stderr.write(`shapes_json : ${result.shapes.length} formes -> ${outFile}\n`);
