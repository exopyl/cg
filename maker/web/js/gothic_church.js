// ===========================================================================
//  Eglise gothique : libelles francais des reglages, modeles et leur region, motifs de refus.
// ===========================================================================
//  Fonctions et tables pures, sans page ni module : cgwasm/tools/check_gothic_church_page.mjs
//  les confronte au catalogue et a la grammaire.
// ===========================================================================

import { completeValues, matchingModel } from "./church_models.js";

export const SHAPE = "Gothic Church";

// Identifiant du parametre (getParams) -> libelle, nom dans la grammaire, choix, titre du groupe qu'il ouvre.
export const LABELS = {
  "Nave width":             { grammar: "largeur", label: "Largeur de la nef (m)", section: "Plan" },
  "Nave height ratio":      { grammar: "elancement", label: "Hauteur sous clef (× largeur)" },
  "Bays":                   { grammar: "travees", label: "Nombre de travées" },
  "Bay length ratio":       { grammar: "travee", label: "Longueur d'une travée (× largeur)" },
  "Aisle width ratio":      { grammar: "basCote", label: "Largeur d'un bas-côté (× largeur)" },
  "Arch pointedness":       { grammar: "brisure", label: "Brisure des voûtes (1 : équilatéral)", section: "Élévation" },
  "Arcade pointedness":     { grammar: "brisureArcades", label: "Brisure des grandes arcades (1 : équilatéral)" },
  "Arcade springing level": { grammar: "chapiteau", label: "Chapiteaux des grandes arcades (× hauteur)" },
  "Triforium floor level":  { grammar: "triforium", label: "Sol du triforium (× hauteur)" },
  "Clerestory sill level":  { grammar: "appui", label: "Appui des fenêtres hautes (× hauteur)" },
  "Clerestory sill slope height": { grammar: "glacis", label: "Appui en pente des fenêtres hautes (m)" },
  "Nave wall top level":    { grammar: "arase", label: "Haut des murs de la nef (× hauteur)" },
  "Nave piers":             { grammar: "piles", label: "Piles de la nef", choices: ["Quatre colonnes", "Une colonnette", "Rondes"] },
  "West front":             { grammar: "facade", label: "Façade", choices: ["Nue", "Pignon, rose et porche"], section: "Façade et fenêtres" },
  "Lancets":                { grammar: "lancettes", label: "Lancettes des fenêtres", choices: ["Selon la largeur", "Deux", "Quatre", "Une, sans remplage"] },
  "Glazing":                { grammar: "vitrages", label: "Vitrages et barlotières", choices: ["Oui", "Non"] },
  "Aisle wall thickness":   { grammar: "murBasCote", label: "Épaisseur des murs des bas-côtés (m)", section: "Contrebutement" },
  "Buttress projection":    { grammar: "contrefort", label: "Saillie des contreforts (m)" },
  "Flyer soffit level":     { grammar: "teteArc", label: "Tête de l'arc-boutant, dessous" },
  "Flyer top level":        { grammar: "teteRampant", label: "Tête de l'arc-boutant, dessus" },
  "Flyer tiers":            { grammar: "batteries", label: "Arcs-boutants superposés", choices: ["Un", "Deux"] },
  "Lower flyer soffit level": { grammar: "teteArcBas", label: "Arc-boutant du bas, dessous de la tête" },
  "Lower flyer top level":  { grammar: "teteRampantBas", label: "Arc-boutant du bas, dessus de la tête" },
  "Flyer slope":            { grammar: "rampant", label: "Pente de l'arc-boutant" },
  "Flyer pier ratio":       { grammar: "culee", label: "Épaisseur des culées (× portée de l'arc)" },
  "Roof slope":             { grammar: "comble", label: "Pente du toit de la nef", section: "Toits et voûtes" },
  "Roof framing":           { grammar: "charpente", label: "Charpente", choices: ["Oui", "Non"] },
  "Web rise":               { grammar: "bombement", label: "Bombement des voûtains (m ; 0 : clefs droites)" },
  "Web thickness":          { grammar: "voutain", label: "Épaisseur des voûtains (m)" },
  "Segments":               { grammar: "segments", label: "Finesse (segments par tour)", section: "Rendu" },
  "Materials":              { grammar: "materiaux", label: "Matières", choices: ["Couleurs", "Aucune", "Textures"] },
};

// Reglages qu'un changement de modele laisse tels quels.
export const KEPT = ["Bays", "Glazing", "Roof framing", "Segments", "Materials"];

// Modeles : ce qui s'ecarte des defauts de la grammaire.
export const MODELS = {
  courant: {},
  elance: {
    "Nave height ratio": 2.5, "Bay length ratio": 0.583, "Aisle width ratio": 0.583, "Arcade springing level": 0.25,
    "Triforium floor level": 0.42, "Flyer soffit level": 0.31, "Flyer top level": 0.51,
  },
  soissons: {
    "Nave width": 12.5, "Nave height ratio": 2.368, "Aisle width ratio": 0.455, "Arcade pointedness": 0.78, "Arcade springing level": 0.3,
    "Triforium floor level": 0.455, "Clerestory sill level": 0.605, "Clerestory sill slope height": 1.7, "Nave wall top level": 1.065,
    "Nave piers": "One shaft", "Lancets": "Two", "Buttress projection": 2.3, "Flyer soffit level": 0.59, "Flyer top level": 0.94, "Flyer tiers": "Two",
    "Flyer slope": 0.7, "Flyer pier ratio": 0.82,
  },
  longpont: {
    "Nave width": 13.4, "Nave height ratio": 2.0075, "Bay length ratio": 0.445, "Arcade pointedness": 0.93, "Arcade springing level": 0.32,
    "Triforium floor level": 0.485, "Nave wall top level": 1.035, "Nave piers": "Round", "Lancets": "Two", "Buttress projection": 3, "Flyer soffit level": 0.77,
    "Flyer top level": 1.01, "Flyer tiers": "Two", "Lower flyer soffit level": 0.29, "Lower flyer top level": 0.55, "Flyer slope": 0.51,
    "Flyer pier ratio": 0.648, "Web rise": 0,
  },
  braisne: {
    "Nave width": 10, "Nave height ratio": 1.78, "Bay length ratio": 0.55, "Aisle width ratio": 0.55, "Arcade pointedness": 0.77, "Arcade springing level": 0.26,
    "Triforium floor level": 0.485, "Clerestory sill level": 0.68, "Nave wall top level": 1.04, "Nave piers": "Round", "West front": "Gabled porch", "Lancets": "Single",
    "Flyer soffit level": 0.6, "Flyer top level": 0.9, "Flyer slope": 0.68, "Roof slope": 1.43, "Web rise": 0.03,
  },
};

// Region de chaque modele, et ce que ses cotes doivent aux sources (src/cgarchi/docs/gothic_church_plan.md, par. 4).
export const NOTES = {
  courant: { title: "Courant", region: "Île-de-France et Picardie", text: "Modèle par défaut, sans copier un édifice précis. Façade nue, provisoire." },
  elance: { title: "Élancé", region: "Île-de-France et Picardie", text: "Nef type de Viollet-le-Duc, sans copier un édifice précis. Façade nue, provisoire." },
  soissons: {
    title: "Soissons", region: "Soissonnais",
    text: "Modèle approché, d'après Dehio et Bezold, pl. 383 et 560. Cotes relevées : nef, travée, bas-côté, hauteurs, piles, arcs-boutants, culées et pied des contreforts. Mesuré par " +
      "nous sur la pl. 383 : rayon des arcs-boutants. Écarts : culées sans leurs deux gradins ni leurs fleurons, tailloirs carrés, œil des fenêtres rond et sans cercles ; façade nue, faute de relevé.",
  },
  longpont: {
    title: "Longpont", region: "Soissonnais",
    text: "Modèle approché, d'après Dehio et Bezold, pl. 383. Cotes relevées : nef, travée, bas-côté, hauteurs, piles, arcs-boutants, culées. Mesuré par nous sur la pl. 383 : rayon des " +
      "arcs-boutants. Les piles rondes y sont une exception, due à des influences parisiennes. Écarts : dessus de l'arc du haut à 1,01 pour 1,02, sous la corniche ; culées à un seul glacis ; " +
      "œil des fenêtres rond, sans ses six lobes ; façade nue, faute de relevé.",
  },
  braisne: {
    title: "Braisne", region: "Laonnais (école, d'après Choisy)",
    text: "Modèle approché, d'après Dehio et Bezold. Cotes relevées (pl. 418) : largeurs de la nef et de la façade, portes, rose, saillies du porche, haut des murs, pente du pignon. Mesuré par nous, à 0,2 m près " +
      "(pl. 365, 381 et 418) : hauteur sous clef, travée, bas-côté, étages, piles rondes, arc-boutant, lancettes, arc et gable du porche, dessin de la rose. Sans source : ressauts du porche, contreforts de la " +
      "façade, toits et cuvette du porche, profondeur des combles latéraux. Écarts : clef à 17,8 m pour 18,1, pour ne pas hausser encore les murs ; faute de place, chapiteaux des arcades à 4,6 pour 5,4, triforium à 8,6 pour 9,2 et dessus de l'arc-boutant plus bas ; entraxe des portes de 7,75 pour 8,0 ; haut des murs " +
      "à 18,5 pour 18,2 ; rose à 13,7 pour 13,5 ; pied du pignon large de 11,4 pour 10,3 et pointe à 26,7 pour 25,4 ; combles latéraux plus bas que la nef, dont la première travée n'a pas de fenêtre haute. Ni transept, ni tour-lanterne, ni sculpture, " +
      "ni tourelles d'escalier.",
  },
};
const GABLED = "Façade à pignon d'après Braisne, du Laonnais (école, d'après Choisy).";

// Textes sous la liste ; `from` : dernier modele reconnu, d'ou part un modele personnalise ; `gabled` : facade a pignon, dont l'origine reste dite.
export function modelNote(model, from, gabled = false) {
  if (!Object.hasOwn(NOTES, model))
    return { region: `Région : ${NOTES[from].region}`, text: `Réglages modifiés à partir du modèle « ${NOTES[from].title} ».${gabled ? ` ${GABLED}` : ""}` };
  return { region: `Région : ${NOTES[model].region}`, text: NOTES[model].text.replace(/ (?=[:;])/g, "\u00a0") };
}

// Valeurs d'un modele pour les reglages non gardes ; `defaults` : getParams d'une forme neuve.
export function modelValues(model, defaults) {
  return completeValues(MODELS[model], KEPT, defaults);
}

// Modele dont `params` a toutes les valeurs, ou "personnalise".
export function modelOf(params, defaults) {
  return matchingModel(Object.keys(MODELS), (model) => modelValues(model, defaults), params);
}

// Motifs des contraintes de grammar_gothic_church.grammar -> leur texte accentue.
export const MOTIVES = {
  "grandes arcades plus hautes que le sol du triforium": "les grandes arcades montent plus haut que le sol du triforium",
  "voute du bas-cote plus haute que le sol du triforium": "la voûte du bas-côté monte plus haut que le sol du triforium",
  "triforium trop bas pour son arcature": "le triforium est trop bas pour son arcature",
  "fenetres hautes sans hauteur sous la voute": "il ne reste pas de hauteur pour les fenêtres hautes sous la voûte",
  "toit du bas-cote trop plat": "le toit du bas-côté est trop plat",
  "toit du bas-cote trop raide": "le toit du bas-côté est trop raide",
  "dessus de l'arc-boutant trop bas pour son arc": "le dessus de l'arc-boutant est trop bas pour son arc",
  "arc-boutant qui entre dans le toit du bas-cote": "l'arc-boutant entre dans le toit du bas-côté",
  "dessus de l'arc-boutant du bas trop bas pour son arc": "le dessus de l'arc-boutant du bas est trop bas pour son arc",
  "arc-boutant du bas qui entre dans le toit du bas-cote": "l'arc-boutant du bas entre dans le toit du bas-côté",
  "arc-boutant du bas qui touche celui du haut": "l'arc-boutant du bas touche celui du haut",
  "contreforts trop courts pour les culees": "les contreforts sont trop courts pour les culées",
  "voute de la nef qui touche la charpente": "la voûte de la nef touche la charpente",
  "arc-boutant plus haut que la corniche": "l'arc-boutant monte plus haut que la corniche",
  "corniche plus basse que le sommet des fenetres hautes": "la corniche est plus basse que le sommet des fenêtres hautes",
  "rose trop basse pour le porche de la facade a pignon": "la rose est trop basse pour le porche de la façade à pignon",
  "nombre de lancettes autre que 1, 2 et 4": "le nombre de lancettes doit être 2 ou 4",
  "travee trop etroite pour son arcature": "la travée est trop étroite pour son arcature",
};

// Que changer, par motif : ↑ monter, ↓ baisser, dans les mots du panneau. Le premier est le reglage en cause.
export const ADVICE = {
  "grandes arcades plus hautes que le sol du triforium": ["↓Arcade springing level", "↓Arcade pointedness", "↑Triforium floor level"],
  "voute du bas-cote plus haute que le sol du triforium": ["↑Triforium floor level", "↓Arcade springing level"],
  "triforium trop bas pour son arcature": ["↑Clerestory sill level", "↓Triforium floor level"],
  "fenetres hautes sans hauteur sous la voute": ["↓Clerestory sill level", "↓Clerestory sill slope height"],
  "toit du bas-cote trop plat": ["↑Clerestory sill level", "↓Triforium floor level"],
  "toit du bas-cote trop raide": ["↓Clerestory sill level", "↑Triforium floor level"],
  "dessus de l'arc-boutant trop bas pour son arc": ["↑Flyer top level", "↓Flyer soffit level"],
  "arc-boutant qui entre dans le toit du bas-cote": ["↑Flyer soffit level", "↓Triforium floor level"],
  "dessus de l'arc-boutant du bas trop bas pour son arc": ["↑Lower flyer top level", "↓Lower flyer soffit level"],
  "arc-boutant du bas qui entre dans le toit du bas-cote": ["↑Lower flyer soffit level", "↓Clerestory sill level"],
  "arc-boutant du bas qui touche celui du haut": ["↓Lower flyer top level", "↑Flyer soffit level"],
  "contreforts trop courts pour les culees": ["↑Buttress projection", "↓Flyer pier ratio"],
  "voute de la nef qui touche la charpente": ["↑Nave wall top level", "↓Web rise"],
  "arc-boutant plus haut que la corniche": ["↓Flyer top level", "↑Nave wall top level"],
  "corniche plus basse que le sommet des fenetres hautes": ["↑Nave wall top level", "↓Roof slope"],
  "rose trop basse pour le porche de la facade a pignon": ["↑Nave height ratio"],
  "travee trop etroite pour son arcature": ["↑Bay length ratio", "↑Nave width"],
};
const advised = (step) => `${step[0] === "↑" ? "monter" : "baisser"} « ${LABELS[step.slice(1)].label} »`;

const WORDS = {
  retires: "retirés", barlotieres: "barlotières", imprimes: "imprimés", retiree: "retirée", epaissis: "épaissis", epaissi: "épaissi", facade: "façade", voutains: "voûtains", echelle: "échelle",
  laisses: "laissés", cotes: "côtés", reglage: "réglage",
};

// Texte de gothic_church_print.cpp, ecrit sans accents ni virgule decimale.
const accentuated = (text) =>
  text.replace(/ mm a cette/g, " mm à cette").replace(/ a toute echelle/g, " à toute échelle").replace(/([\d.]+) a ([\d.]+) m\b/g, "$1 à $2 m")
    .replace(/\b[a-z]+\b/g, (w) => (Object.hasOwn(WORDS, w) ? WORDS[w] : w)).replace(/(\d)\.(\d)/g, "$1,$2");

// Ecart annonce par un export pour l'impression.
export function frenchNote(note) {
  const text = accentuated(note);
  return text.charAt(0).toUpperCase() + text.slice(1);
}

// « <categorie> (<parametre>) : <source>, l. <n> : <motif> », nue ou precedee de « réglages refusés, », en une phrase qui nomme le reglage de la page.
// Sans suite au motif, elle dit dans quel sens changer les reglages. Un texte d'une autre forme est rendu tel quel.
export function frenchRefusal(error) {
  const parts = /^(?:réglages refusés, )?[a-z-]+ \((\w+)\) : .*?, l\. \d+ : (.*)$/.exec(error);
  if (!parts) return error;
  const [, grammar, motif] = parts;
  const setting = Object.values(LABELS).find((l) => l.grammar === grammar);
  const known = Object.keys(MOTIVES).find((m) => motif.startsWith(m));
  if (known === motif && Object.hasOwn(ADVICE, known)) return `${MOTIVES[known]} : ${ADVICE[known].map(advised).join(", ou ")}.`;
  const text = known ? MOTIVES[known] + accentuated(motif.slice(known.length)) : motif;
  return setting ? `${text}. Réglage en cause : « ${setting.label} ».` : `${text}.`;
}
