// ===========================================================================
//  Modeles des pages d'eglises : fonctions communes, et edifices des pages romanes.
// ===========================================================================
//  Fonctions et tables pures, sans page ni module : cgwasm/tools/check_church_models.mjs les
//  confronte au catalogue, aux grammaires et au plan (src/cgarchi/docs/regional_churches_plan.md).
// ===========================================================================

// Nom de la liste quand les reglages ne sont ceux d'aucun modele.
export const CUSTOM = "personnalise";

// Valeurs d'un modele pour tous les reglages non gardes. `defaults` : getParams d'une forme neuve ;
// un choix se nomme par son texte dans le module.
export function completeValues(values, kept, defaults) {
  const numeric = (p, v) => (typeof v === "string" ? p.choices.indexOf(v) : v);
  return Object.fromEntries(defaults.filter((p) => !kept.includes(p.id)).map((p) => [p.id, numeric(p, values[p.id] ?? p.value)]));
}

// Premier des modeles `names` dont `params` a toutes les valeurs, ou CUSTOM ; `valuesOf(name)` : completeValues.
export function matchingModel(names, valuesOf, params) {
  const value = Object.fromEntries(params.map((p) => [p.id, p.value]));
  const same = (name) => Object.entries(valuesOf(name)).every(([id, v]) => Math.abs(value[id] - v) < 1e-5);
  return names.find(same) ?? CUSTOM;
}

// Reglages d'une page qu'un changement de modele laisse tels quels.
const FINISHES = ["Door leaves", "Glazing", "Segments", "Materials"];

// Pages romanes. `free` : reglages qu'un changement de modele laisse tels quels ; `above` : hauteur du sommet au-dessus du faite, en m.
// Le modele `defaut` est l'eglise de la page : les defauts de la grammaire, sans autre valeur. Il est regional, sans `origin`, ou
// un edifice, comme les autres :
//   sourced : reglage -> [valeur, ce qui la donne] ; cotes de Dehio et Bezold, relevees au README roman, [D] : deduites,
//             [C] : par convention, dite dans `gaps`. Une valeur peut etre celle du defaut ;
//   adapted : reglage sans cote dont le defaut est refuse -> valeur admise la plus proche du defaut, a 0,1 m pres ;
//   borrowed : tous les autres reglages, quand ils viennent d'un edifice, celui de `defaut` ; absent, ils sont au defaut d'une eglise
//             regionale ;
//   ridge   : faite, en m, du modele construit, puis de la source ;
//   gaps    : ce que la grammaire ne rend pas, le faite a part.
// Un reglage absent de `sourced` et de `adapted` garde le defaut de la page.
export const CHURCHES = {
  church: {
    shape: "Romanesque Church", free: ["Bays", "Bells", ...FINISHES],
    models: {
      defaut: { title: "Église rurale du Beauvaisis", region: "Beauvaisis" },
    },
  },
  basilica: {
    shape: "Romanesque Basilica", free: ["Bays", ...FINISHES],
    models: {
      defaut: { title: "Basilique charpentée du Beauvaisis", region: "Beauvaisis" },
      "santi-apostoli": {
        title: "Santi Apostoli, Florence", region: "Toscane", origin: "Dehio et Bezold, pl. 72",
        sourced: {
          "Nave width": [5.9, "vide de la nef"],
          "Aisle width": [2.9, "vide des bas-côtés"],
          "Bay length": [3.45, "travée"],
          "Wall thickness": [0.55, "[D] 13,9 m hors œuvre ; mur haut de 0,55 à 0,65 m"],
          "Nave wall height": [12.3, "[D] dessus de l'entrait à 12,0 m"],
          "Roof slope": [0.38, "21° et environ 20°"],
          "Arcade springing": [5.2, "imposte des arcades"],
          "Pier width": [0.5, "[D] clef des arcades à 6,8 m : 0,25 m, sous le minimum du réglage"],
          "Pilaster projection": [0, "colonnes, sans dosseret"],
        },
        adapted: { "Apse diameter": 5.3, "Clerestory sill": 8.9 },
        ridge: [13.9, 13.6],
        gaps: "piles de 0,50 m, minimum du réglage, au lieu de colonnes à chapiteau corinthien ; clef des arcades à 6,68 m pour 6,8",
      },
    },
  },
  vaulted: {
    shape: "Romanesque Vaulted Church", free: ["Bays", "Bells", ...FINISHES],
    models: {
      defaut: { title: "Église voûtée du Poitou", region: "Poitou" },
      "notre-dame-la-grande": {
        title: "Notre-Dame-la-Grande, Poitiers", region: "Poitou", origin: "Dehio et Bezold, pl. 124",
        sourced: {
          "Nave width": [5.9, "berceau"],
          "Aisle width": [2.8, "bas-côtés"],
          "Bay length": [4.6, "[D] travées inégales de 4,0 à 5,3 m"],
          "Wall thickness": [1.175, "[D] 16,2 m hors œuvre"],
          "Outer wall height": [11.2, "égout"],
          "Roof slope": [0.625, "32°"],
          "Vault springing": [9.3, "imposte du berceau"],
          "Vault pointedness": [0.5, "plein cintre"],
          "Aisle vaults": ["Groin with ribs", "arêtes entre doubleaux (Choisy II, p. 204-205)"],
          "Arcade springing": [6.6, "[D] imposte des bas-côtés"],
          "Cornices": ["Arches", "arceaux sur têtes (Viollet-le-Duc, SCULPTURE, fig. 34)"],
        },
        adapted: { "Apse height": 7.1, "Facade window sill": 6.5 },
        ridge: [16.5, 15.6],
        gaps: "ni sculpture, ni tourelles, ni coupole de croisée, ni chéneau de pierre ; pas de rang d'arcs au-dessus du portail, faute de place ; travées égales de 4,6 m pour 4,0 à 5,3 ; voûtes des bas-côtés à 9,3 m pour 8,45",
      },
      "saint-nazaire": {
        title: "Saint-Nazaire, Carcassonne", region: "Languedoc", origin: "Dehio et Bezold, pl. 122",
        sourced: {
          "Nave width": [7.3, "berceau"],
          "Aisle width": [2.9, "bas-côtés"],
          "Wall thickness": [1.325, "[D] 18,4 m hors œuvre"],
          "Outer wall height": [12.4, "[D] faîte à 17,3 m"],
          "Roof slope": [0.51, "27°"],
          "Vault springing": [10.7, "imposte haute"],
          "Vault pointedness": [0.777, "[D] clef à 16,0 m"],
          "Facade": ["Plain", "[C] façade non décrite ; l'arcature est un trait du Poitou"],
        },
        adapted: { "Arcade springing": 8.8, "Aisle window sill": 5, "Facade window sill": 7.9 },
        ridge: [17.3, 17.3],
        gaps: "voûtes des bas-côtés à 10,7 m pour 12,6, en demi-berceaux quand la source montre trois berceaux presque égaux ; piles toutes carrées, quand une au moins est ronde ; façade nue par convention, faute de description",
      },
    },
  },
  // Les sources comptent les travees.
  provence: {
    shape: "Romanesque Provencal Church", free: FINISHES, above: 0.4,
    models: {
      defaut: {
        title: "Saint-Gabriel, Tarascon", region: "Provence", origin: "Dehio et Bezold, pl. 93 et 95, et MacGibbon, fig. 73",
        sourced: {
          "Nave width": [5.9, "berceau"],
          "Bays": [3, "trois travées"],
          "Vault springing": [8.6, "imposte"],
          "Vault crown": [12.1, "clef du berceau"],
          "Ridge height": [12.8, "faîte"],
          "Roof slope": [0.532, "28°"],
          "Niche depth": [0.75, "profondeur des niches"],
          "Back wall thickness": [1.3, "[D] 10,0 m hors œuvre"],
          "Niche springing": [5.6, "imposte des niches, de 5,5 à 5,7 m"],
          "Niche width": [3.8, "[D] clef des niches à 7,5 m"],
          "Pilaster projection": [0.65, "[D] 4,6 m entre pilastres"],
          "Buttress projection": [1.5, "saillie de 1,4 à 1,7 m"],
          "Buttress width": [1.3, "largeur du contrefort"],
          "Apse diameter": [4.7, "abside"],
          "Apse height": [5.25, "[D] clef à 6,6 m du sol relevé"],
          "Sanctuary steps": [5, "cinq marches"],
          "Facade": ["Saint-Gabriel", "façade de la fig. 73"],
        },
        ridge: [12.8, 12.8],
        gaps: "abside ronde au-dehors au lieu de pans ; travées égales de 5,7 m pour 6,1 et 4,9 ; colonnes lisses ; ni impostes sculptées, ni symboles des évangélistes ; oculus à 10,4 m pour 10, hors de la corniche",
      },
      "saintes-maries": {
        title: "Les Saintes-Maries-de-la-Mer", region: "Provence", origin: "Dehio et Bezold, pl. 93 et 96",
        sourced: {
          "Nave width": [8.8, "berceau"],
          "Bays": [6, "six travées"],
          "Bay length": [6.3, "travée"],
          "Vault springing": [8.8, "imposte"],
          "Vault crown": [13.9, "clef du berceau"],
          "Ridge height": [15.2, "faîte"],
          "Roof slope": [0.532, "28°"],
          "Niche depth": [0.55, "9,9 m de fond à fond des niches"],
          "Back wall thickness": [1.4, "[D] 12,7 m hors œuvre"],
          "Buttress projection": [1.1, "saillie du contrefort"],
          "Buttress width": [1.6, "largeur du contrefort"],
          "Apse diameter": [6.4, "abside"],
          "Facade": ["Plain", "[C] façade non décrite"],
        },
        borrowed: ["Niche width", "Niche springing", "Pilaster projection", "Rib half-width", "Apse height", "Sanctuary steps", "Window width", "Window ratio"],
        ridge: [15.2, 15.2],
        gaps: "ni crypte, ni fortification, ni colonnettes dans l'abside ; façade nue, faute de relevé",
      },
      "montmajour": {
        title: "Montmajour, église abbatiale", region: "Provence", origin: "Dehio et Bezold, pl. 96",
        sourced: {
          "Nave width": [11.5, "berceau"],
          "Vault springing": [9.7, "imposte"],
          "Vault crown": [16.3, "clef du berceau"],
          "Ridge height": [17.5, "faîte"],
          "Roof slope": [0.51, "27°"],
          "Niche depth": [1.05, "13,6 m de fond à fond des niches"],
          "Back wall thickness": [1.5, "[D] 16,6 m hors œuvre"],
          "Buttress projection": [1.25, "saillie du contrefort"],
          "Apse diameter": [9.2, "[D] 0,80 fois la nef, comme à Saint-Gabriel ; 0,75 à 0,93 en Provence"],
          "Apse height": [4.9, "[D] arc de l'abside sous la naissance du berceau"],
          "Facade": ["Plain", "[C] façade non décrite"],
        },
        borrowed: ["Bays", "Bay length", "Niche width", "Niche springing", "Pilaster projection", "Rib half-width", "Buttress width", "Sanctuary steps", "Window width", "Window ratio"],
        ridge: [17.5, 17.5],
        gaps: "seule la coupe de la nef est cotée ; façade nue, faute de relevé",
      },
    },
  },
};

// Noms francais des reglages que la note cite, avec le libelle du panneau.
const FRENCH = {
  "Back wall thickness": "épaisseur du mur au fond des niches",
  "Bays": "nombre de travées",
  "Buttress width": "largeur des contreforts",
  "Niche springing": "naissance de leur arc",
  "Niche width": "largeur des niches",
  "Pilaster projection": "saillie des pilastres",
  "Rib half-width": "largeur des pilastres",
  "Sanctuary steps": "marches du sanctuaire",
  "Window ratio": "hauteur des fenêtres",
  "Window width": "largeur des fenêtres",
  "Aisle window sill": "appui des fenêtres des bas-côtés",
  "Apse diameter": "diamètre de l'abside",
  "Apse height": "naissance de la voûte de l'abside",
  "Arcade springing": "naissance des arcades",
  "Bay length": "longueur des travées",
  "Clerestory sill": "appui des fenêtres hautes",
  "Facade window sill": "appui de la fenêtre de façade",
  "Nave wall height": "hauteur du mur de la nef",
  "Outer wall height": "hauteur des murs extérieurs",
  "Pier width": "largeur des piles",
  "Vault pointedness": "brisure de la voûte",
  "Wall thickness": "épaisseur des murs",
};
const named = (id) => `${FRENCH[id]} (${id})`;
const metres = (value) => `${String(value).replace(".", ",")} m`;

// Valeurs propres a un modele : celles des sources, puis celles que la grammaire impose.
export function ownValues({ sourced = {}, adapted = {} }) {
  return { ...Object.fromEntries(Object.entries(sourced).map(([id, [value]]) => [id, value])), ...adapted };
}

export const modelValues = (church, name, defaults) => completeValues(ownValues(church.models[name]), church.free, defaults);

export const modelOf = (church, params, defaults) =>
  matchingModel(Object.keys(church.models), (name) => modelValues(church, name, defaults), params);

// Modele demande par l'adresse (`search` : location.search, ?modele=...), ou null s'il n'est pas de la page.
export function askedModel(church, search) {
  const asked = new URLSearchParams(search).get("modele");
  return asked !== null && Object.hasOwn(church.models, asked) ? asked : null;
}

// Textes sous la liste, region puis origine et ecarts du modele `name` ; `from` : dernier modele reconnu, d'ou part un modele personnalise.
export function modelNote(church, name, from) {
  if (name === CUSTOM) {
    const { title, region } = church.models[from];
    return { region: `Région : ${region}`, text: `Réglages modifiés à partir du modèle « ${title} ».` };
  }
  const { origin, sourced = {}, adapted = {}, borrowed, ridge, gaps } = church.models[name], region = `Région : ${church.models[name].region}`;
  if (!origin) return { region, text: "Modèle par défaut, sans copier un édifice précis." };
  const deduced = Object.keys(sourced).filter((id) => sourced[id][1].startsWith("[D]")).map(named).join(", ");
  const nearest = Object.entries(adapted).map(([id, value]) => `${named(id)} ${metres(value)}`).join(", ");
  const top = ridge[0] === ridge[1] ? "" : ` ; faîte à ${metres(ridge[0])} pour ${String(ridge[1]).replace(".", ",")}`;
  const others = borrowed
    ? `Sans cote ici, et repris de ${church.models.defaut.title} : ${borrowed.map((id) => FRENCH[id]).join(", ")}. `
    : `Les autres réglages n'ont pas de cote : ils sont au défaut${church.free.includes("Bays") ? ", ou laissés libres comme le nombre de travées" : ""}. `;
  const text = `Modèle approché, d'après ${origin}. Cotes relevées dans les sources, sauf celles-ci, déduites : ${deduced}. ` +
    (nearest ? `Sans cote, et impossibles ici à leur défaut : ${nearest}, valeurs admises les plus proches du défaut. ` : "") +
    `${others}Écarts : ${gaps}${top}.`;
  return { region, text: text.replace(/ (?=[:;])/g, "\u00a0") };
}
