// ===========================================================================
//  Eglise gothique : libelles francais des reglages, modeles, motifs de refus.
// ===========================================================================
//  Fonctions et tables pures, sans page ni module : cgwasm/tools/check_gothic_church_page.mjs
//  les confronte au catalogue et a la grammaire.
// ===========================================================================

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
  "Lancets":                { grammar: "lancettes", label: "Lancettes des fenêtres", choices: ["Selon la largeur", "Deux", "Quatre"], section: "Fenêtres" },
  "Glazing":                { grammar: "vitrages", label: "Vitrages et barlotières", choices: ["Oui", "Non"] },
  "Aisle wall thickness":   { grammar: "murBasCote", label: "Épaisseur des murs des bas-côtés (m)", section: "Contrebutement" },
  "Buttress projection":    { grammar: "contrefort", label: "Saillie des contreforts (m)" },
  "Flyer soffit level":     { grammar: "teteArc", label: "Tête de l'arc-boutant, dessous" },
  "Flyer top level":        { grammar: "teteRampant", label: "Tête de l'arc-boutant, dessus" },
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
export const KEPT = ["Bays", "Lancets", "Glazing", "Roof framing", "Segments", "Materials"];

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
    "Flyer soffit level": 0.59, "Flyer top level": 0.94, "Flyer slope": 0.7,
  },
  longpont: {
    "Nave width": 13.4, "Nave height ratio": 2.0075, "Bay length ratio": 0.445, "Arcade pointedness": 0.93, "Arcade springing level": 0.32,
    "Triforium floor level": 0.485, "Nave wall top level": 1.035, "Buttress projection": 3, "Flyer soffit level": 0.29, "Flyer top level": 0.55,
    "Flyer slope": 0.51, "Flyer pier ratio": 0.648, "Web rise": 0,
  },
};

// Valeurs d'un modele pour les reglages non gardes ; `defaults` : getParams d'une forme neuve.
export function modelValues(model, defaults) {
  return Object.fromEntries(defaults.filter((p) => !KEPT.includes(p.id)).map((p) => [p.id, MODELS[model][p.id] ?? p.value]));
}

// Modele dont `params` a toutes les valeurs, ou "personnalise".
export function modelOf(params, defaults) {
  const value = Object.fromEntries(params.map((p) => [p.id, p.value]));
  const same = (model) => Object.entries(modelValues(model, defaults)).every(([id, v]) => Math.abs(value[id] - v) < 1e-5);
  return Object.keys(MODELS).find(same) ?? "personnalise";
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
  "contreforts trop courts pour les culees": "les contreforts sont trop courts pour les culées",
  "voute de la nef qui touche la charpente": "la voûte de la nef touche la charpente",
  "arc-boutant plus haut que la corniche": "l'arc-boutant monte plus haut que la corniche",
  "corniche plus basse que le sommet des fenetres hautes": "la corniche est plus basse que le sommet des fenêtres hautes",
  "nombre de lancettes autre que 2 et 4": "le nombre de lancettes doit être 2 ou 4",
  "travee trop etroite pour son arcature": "la travée est trop étroite pour son arcature",
};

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
// Un texte d'une autre forme est rendu tel quel.
export function frenchRefusal(error) {
  const parts = /^(?:réglages refusés, )?[a-z-]+ \((\w+)\) : .*?, l\. \d+ : (.*)$/.exec(error);
  if (!parts) return error;
  const [, grammar, motif] = parts;
  const setting = Object.values(LABELS).find((l) => l.grammar === grammar);
  const known = Object.keys(MOTIVES).find((m) => motif.startsWith(m));
  const text = known ? MOTIVES[known] + accentuated(motif.slice(known.length)) : motif;
  return setting ? `${text}. Réglage en cause : « ${setting.label} ».` : `${text}.`;
}
