// Contrôle des règles et des `let` recopiés d'une grammaire d'église à l'autre, romane ou gothique : le langage n'a pas d'inclusion.
//
// Usage : node cgwasm/tools/check_shared_rules.mjs [--accords]
//
// Un nom défini dans plusieurs grammaires y a le même texte, commentaires et blancs à part, sauf s'il est dans `DIFFERENT`, qui dit
// quelles grammaires s'accordent. Une règle changée dans une seule grammaire fait échouer le contrôle, comme un nom de `DIFFERENT`
// devenu identique partout. Une grammaire neuve s'ajoute à `GRAMMARS` ; `--accords` écrit alors les différences à relire, puis à déclarer.
//
// Un nom dont chaque grammaire a son propre texte n'est pas protégé : aucun autre texte ne dit qu'il a changé. Le dernier message les compte.
// Les contraintes et les paramètres ne sont pas comparés. Le contrôle signale un oubli, il ne dit pas quelle version est la bonne.
// Chaque exécution vérifie d'abord que des grammaires altérées sont refusées. Code 1 au moindre écart.

import { readFileSync } from "node:fs";

// Nom court -> grammar_<fichier>.grammar
const GRAMMARS = { basilica: "romanesque_basilica", church: "romanesque_church", vaulted: "romanesque_vaulted", provence: "romanesque_provence", gothic: "gothic_church", small: "gothic_small_church" };

// Accords -> noms : « a b | c » quand a et b ont le même texte, et c un autre.
const DIFFERENT_BY_AGREEMENT = {
  "basilica church small | vaulted | gothic":
    "saillieBandeau",
  "basilica church vaulted provence small | gothic":
    "epBarre pasBarres priseVerre",
  "basilica church vaulted provence | gothic | small":
    "secante yInt",
  "basilica church vaulted provence | small":
    "Gond Vantaux demiJour largeurVantail tableau",
  "basilica church vaulted | provence":
    "Languette avantToit debordAbside hPortail largeurAppui poseVantail priseGond rAbsideExt xExt zTraverseHaute",
  "basilica church vaulted | provence | gothic":
    "demiPortail",
  "basilica church vaulted | provence | gothic | small":
    "yExt",
  "basilica church vaulted | provence | small":
    "Traverse Vantail marge profondeurVerre",
  "basilica church vaulted | small":
    "echelle",
  "basilica church | gothic":
    "dChevron demiChevron demiEntrait demiPoincon pasChevrons tenon",
  "basilica church | provence":
    "demiMarche epLinteau epTympan hMarche retraitLinteau retraitTympan sousTuile zNaissance",
  "basilica church | provence | small":
    "hLinteau",
  "basilica church | small":
    "dArbaletrier dPanne hEntrait",
  "basilica church | vaulted":
    "Arc Encadrement Faitiere Jambage azimutModillon largeurContrefort nClaveaux nFaitieres nTraversesCintre pasFaitieres " +
    "queueAbside zCintreVantail zPortailExt zTraverseCintre",
  "basilica church | vaulted | gothic":
    "zTete",
  "basilica church | vaulted | gothic small":
    "zFaite",
  "basilica church | vaulted | provence":
    "Bois hBandeau",
  "basilica church | vaulted | provence | small":
    "hVantail",
  "basilica church | vaulted | small":
    "sousToit",
  "basilica small | church vaulted provence":
    "nBarres",
  "basilica vaulted provence | church":
    "xInt",
  "basilica vaulted provence | gothic":
    "axe",
  "basilica vaulted provence | gothic small":
    "prise",
  "basilica vaulted | church":
    "demiPortailExt hArcFacade lateralAbside sinDemiPas sousCornicheAbside",
  "basilica vaulted | church | provence":
    "zTabletteAbside",
  "basilica vaulted | gothic":
    "hTailloir",
  "basilica vaulted | gothic | small":
    "ouverture yBExt yBInt",
  "basilica | church":
    "BandeauAbside BandeauContrefort BandeauFacade Bandeaux Chaines Chantignole Chevron EncadrementAbside Faitieres " +
    "PaireChantignoles PaireChevrons PairePannes PairePiedroitsAbside PiedroitAbside RetourNord RetourSud ToitNef avecTympan " +
    "bandeNef bandeauAbside bandeauFacade bandeauNef contourne cornicheNef hArcNef harpeNef harpeOuest lateralNef nChevrons " +
    "passeAuDessus sousEntrait sousPanne tPanne yAngle",
  "basilica | church provence | vaulted":
    "zAppuiAbside",
  "basilica | church vaulted":
    "avecCorniche hModillon saillieModillon xModillon",
  "basilica | church vaulted | provence":
    "xDedans",
  "basilica | church vaulted | provence | small":
    "Montant",
  "basilica | church | gothic":
    "zChapiteau",
  "basilica | church | gothic | small":
    "Charpente Ferme",
  "basilica | church | provence":
    "MontantAbside Sanctuaire VitrageAbside xSol",
  "basilica | church | provence | small":
    "Tympan",
  "basilica | church | small":
    "Arbaletrier Panne",
  "basilica | church | vaulted":
    "EncadrementFacade Encadrements EncadrementsAbside Modillon ModillonAbside ModillonsTravee VitragesAbside anneauAbside " +
    "hArcAbside horsBaie lateralFacade nModillons placeDroit vitrageAbside",
  "basilica | church | vaulted provence":
    "zAbside",
  "basilica | church | vaulted | provence":
    "Chevet Contreforts Corniche CornicheAbside PaireContreforts Vitrages cornicheAbside placeRabattu saillieTablette " +
    "zContrefort",
  "basilica | church | vaulted | provence | gothic":
    "debutTravee finTravee",
  "basilica | church | vaulted | provence | gothic | small":
    "Facade Sol Vitrage epTablette",
  "basilica | gothic":
    "CharpenteBasCote DemiFerme Piles Versant piedChevron zAppui",
  "basilica | gothic small":
    "dessousTablette",
  "basilica | gothic | small":
    "BandeauNef CornicheBasCote CornicheNef Pan",
  "basilica | provence":
    "demiSol",
  "basilica | small":
    "Contrefiche MurChoeur basBandeau hFenetreBasse hFenetreHaute yContrefiche",
  "basilica | vaulted":
    "Absidiole Absidioles EncadrementAbsidiole EncadrementsAbsidioles EncadrementsBas EncadrementsBouts FenetreBasse " +
    "FenetreDeBout Tablette Tailloir VitragesAbsidioles VitragesDeBout avecAbsidioles clef fenetreAbsidiole hArcAbsidiole " +
    "hArcBas lateralAbsidiole lateralBout nArceaux rAbsidioleExt saillieDosseret sousEgout zAbsidiole zAppuiAbsidiole",
  "basilica | vaulted | gothic":
    "MurNef horsPile",
  "basilica | vaulted | gothic | small":
    "demiTailloir",
  "basilica | vaulted | provence":
    "Colonne",
  "basilica | vaulted | provence | small":
    "Bloc",
  "basilica | vaulted | small":
    "MurBasCote MurEst",
  "church | gothic":
    "Colonnette hArcature saillieArcature surhaussement zRampant",
  "church | gothic small":
    "demiPignon",
  "church | gothic | small":
    "demiFacade",
  "church | provence":
    "demiCorbeau xCorbeau zPignon zToit",
  "church | vaulted":
    "Archivolte Clocher Cloches CornicheMur EncadrementsCloches Imposte PaireColonnettes RangCloches demiClocher hArcCloches " +
    "pasArcatureMin sousCorniche zCloches zSemelle",
  "church | vaulted | gothic | small":
    "Arcature pasArcature",
  "church | vaulted | provence":
    "Contrefort hBase hDe hSocle zTablette",
  "church | vaulted | provence | gothic":
    "hChapiteau",
  "church | vaulted | provence | gothic | small":
    "Eglise",
  "church | vaulted | provence | small":
    "Berceau",
  "church | vaulted | small":
    "zImposte",
  "gothic | small":
    "Appentis BandeauPan ContrefortOuest CornichePan FiletMur RampantBas Rampants S VouteAbside VouteBasCote VouteNef " +
    "VoutesBasCote aplombBas appuiBas assise demiPorte demiTable demiTableBasse demiTrumeau epaisseurToit fondBandeau hPanne " +
    "ligne milieu naissanceBasse naissanceHaute nuFacade ouestToits piedNef piedNefTablette porteeBasse porteeFormeret " +
    "porteePan priseCorniche rSol rayonArcade rayonClef rayonDoubleau saillieBasse saillieCorniche saillieTable sommetArc " +
    "sommetRouleau surAppentis toit xEst xFerme yAxe ySol zArase zTeteBas",
  "provence | gothic":
    "saillieHaute zNaissanceArc",
  "provence | gothic | small":
    "Rouleau bande",
  "provence | small":
    "ebrasement epAvant hTable",
  "vaulted | gothic":
    "BasCote demiDosseret demiMilieu rayonArc xTete",
  "vaulted | gothic | small":
    "Pile",
  "vaulted | provence":
    "cNef rFut rNef zArc",
  "vaulted | provence | gothic":
    "Bandeau",
  "vaulted | provence | gothic | small":
    "Toit",
  "vaulted | provence | small":
    "demiDe montee",
  "vaulted | small":
    "ColonnettePortail Fut ecart nArcs pansFut zNaissancePortail",
};
const DIFFERENT = Object.fromEntries(Object.entries(DIFFERENT_BY_AGREEMENT).flatMap(([seen, names]) => names.split(" ").map((name) => [name, seen])));

// Nom -> texte des `let` et des règles d'une grammaire, corps compris ; les variantes gardées d'une règle se suivent dans l'ordre.
function definitions(source) {
  const found = new Map(), lines = source.split(/\r?\n/).map((l) => l.replace(/("(?:\\"|[^"])*")|#.*/g, (_, text) => text ?? ""));
  for (let i = 0; i < lines.length; i++) {
    const head = /^let (\w+)/.exec(lines[i]) ?? /^(\w+)\b.*-->/.exec(lines[i]);
    if (!head) continue;
    const body = [];
    let depth = 0;
    do {
      if (i >= lines.length) throw new Error(`${head[1]} : accolade non fermée`);
      for (const c of lines[i].replace(/"(?:\\"|[^"])*"/g, "")) depth += "({[".includes(c) ? 1 : ")}]".includes(c) ? -1 : 0;
      body.push(lines[i++]);
    } while (depth > 0);
    i--;
    const text = body.map((l) => l.trim().replace(/\s+/g, " ")).filter(Boolean).join("\n");
    found.set(head[1], found.has(head[1]) ? `${found.get(head[1])}\n${text}` : text);
  }
  return found;
}

const tablesOf = (sources) => Object.fromEntries(Object.entries(sources).map(([grammar, source]) => [grammar, definitions(source)]));
const namesOf = (tables) => [...new Set(Object.values(tables).flatMap((t) => [...t.keys()]))].sort();

// Groupes de grammaires où `name` a le même texte, dans l'ordre des grammaires.
function agreement(name, tables) {
  const groups = new Map();
  for (const [grammar, table] of Object.entries(tables)) {
    const text = table.get(name);
    if (text !== undefined) groups.set(text, [...(groups.get(text) ?? []), grammar]);
  }
  return [...groups.values()].map((g) => g.join(" "));
}

function sharedRuleFailures(sources, different) {
  const tables = tablesOf(sources), names = namesOf(tables), failures = [];
  let shared = 0;
  for (const name of names) {
    const groups = agreement(name, tables), seen = groups.join(" | "), expected = different[name];
    if (expected === undefined) {
      if (groups.length > 1) failures.push(`${name} : textes différents, ${seen}`);
      else if (groups[0].includes(" ")) shared++;
    } else if (groups.length < 2) failures.push(`${name} : plus aucune différence, à retirer de DIFFERENT`);
    else if (seen !== expected) failures.push(`${name} : accords « ${seen} », attendus « ${expected} »`);
  }
  for (const name of Object.keys(different)) if (!names.includes(name)) failures.push(`${name} : absent des grammaires, à retirer de DIFFERENT`);
  return { failures, shared };
}

const read = (file) => readFileSync(new URL(`../../src/cgarchi/data/grammar_${file}.grammar`, import.meta.url), "utf8");
const sources = Object.fromEntries(Object.entries(GRAMMARS).map(([name, file]) => [name, read(file)]));

if (process.argv[2] === "--accords") {
  const tables = tablesOf(sources);
  const names = new Map();
  for (const name of namesOf(tables)) {
    const groups = agreement(name, tables), seen = groups.join(" | ");
    if (groups.length > 1) names.set(seen, [...(names.get(seen) ?? []), name]);
  }
  for (const seen of [...names.keys()].sort()) console.log(`"${seen}": "${names.get(seen).join(" ")}",`);
  process.exit(0);
}

// Cas négatifs, sur les grammaires du dépôt : chaque altération est signalée sous le nom altéré.
function altered(grammar, from, to) {
  if (!sources[grammar].includes(from)) throw new Error(`cas négatif sans objet, ${grammar} : ${from}`);
  return { ...sources, [grammar]: sources[grammar].replace(from, () => to) };
}
const without = (name) => Object.fromEntries(Object.entries(DIFFERENT).filter(([n]) => n !== name));
const NEGATIVE = [
  ["règle commune altérée dans une grammaire", "Entrait", altered("church", "section = polygone u [ya, yb, yb, ya] h [zh - hEntrait, zh - hEntrait, zh, zh] m",
    "section = polygone u [ya, yb, yb, ya] h [zh - 2 * hEntrait, zh - hEntrait, zh, zh] m")],
  ["`let` commun aux deux gothiques, altéré dans une seule", "sinPan", altered("small", "let sinPan = tanPan * cosPan", "let sinPan = 2 * tanPan * cosPan")],
  ["règle commune aux trois, altérée dans une seule", "Penture", altered("vaulted", "g * 0.8 * largeurVantail", "g * 0.9 * largeurVantail")],
  ["`let` commun altéré", "hEntrait", altered("basilica", "let hEntrait = 0.25", "let hEntrait = 0.26")],
  ["condition d'une règle commune altérée", "Retrousse", altered("church", "Retrousse(x: num) : hLibre >= hLibreMin", "Retrousse(x: num) : hLibre > hLibreMin")],
  ["accord rompu parmi les différences déclarées", "Faitiere", altered("church", "--> roman.faitiere {", "--> roman.faitiere {\n    x1 = 0 m")],
  ["différence non déclarée", "Modillon", sources, without("Modillon")],
  ["différence déclarée à tort", "Penture", sources, { ...DIFFERENT, Penture: "basilica | church vaulted" }],
  ["nom disparu", "Inconnue", sources, { ...DIFFERENT, Inconnue: "basilica | church" }],
  ["copie neuve et divergente", "Penture", { ...sources, neuve: "Penture(face: str) --> {\n}\n" }],
];
const failures = [];
for (const [label, name, changed, different = DIFFERENT] of NEGATIVE)
  if (!sharedRuleFailures(changed, different).failures.some((f) => f.startsWith(`${name} :`))) failures.push(`cas négatif non vu : ${label}`);

const result = sharedRuleFailures(sources, DIFFERENT);
failures.push(...result.failures);
if (result.shared < 100) failures.push(`${result.shared} définitions communes seulement : lecture des grammaires en défaut`);
for (const f of failures) process.stderr.write(`ÉCHEC : ${f}\n`);
if (failures.length) process.exit(1);
const alone = Object.values(DIFFERENT).filter((seen) => seen.split(" | ").every((group) => !group.includes(" "))).length;
console.log(`check_shared_rules : ${result.shared} définitions identiques, ${Object.keys(DIFFERENT).length} différences déclarées, dont ${alone} noms non protégés, ` +
  `${NEGATIVE.length} cas négatifs vus`);
