// ===========================================================================
//  Modeles des pages d'eglises : fonctions communes, et edifices des pages romanes et de la petite eglise gothique.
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

// Marque en tete de ce qui donne une valeur -> son texte dans la note ; sans marque : relevee au README roman, ou gothique.
const MARKS = { "[M]": "mesurées par nous sur les planches, cotes à 0,1 m près", "[D]": "déduites", "[C]": "sans source, par convention" };

// Pages romanes et petite eglise gothique. `free` : reglages qu'un changement de modele laisse tels quels ; `ridge` : faite de la couverture, en m, puis sa cote.
// Le modele `defaut` est l'eglise de la page : les defauts de la grammaire, sans autre valeur. Il est regional, sans `origin`, ou
// un edifice, comme les autres :
//   sourced : reglage -> [valeur, ce qui la donne] ; cotes de Dehio et Bezold, relevees au README roman, ou marquees
//             (MARKS) : [M] mesurees sur la planche, [D] deduites, [C] par convention, dite dans `gaps`. Une valeur peut etre celle du defaut ;
//   adapted : reglage sans cote dont le defaut est refuse -> valeur admise la plus proche du defaut, a 0,1 m pres ;
//   borrowed : tous les autres reglages, quand ils viennent d'un edifice, celui de `defaut` ; vide : tous sont cotes ; absent, ils sont au defaut d'une eglise
//             regionale ;
//   ridge   : faite, en m, du modele construit, puis de la source ; un seul nombre si la source n'en donne pas ;
//   gaps    : ce que la grammaire ne rend pas, le faite a part.
// Un reglage absent de `sourced` et de `adapted` garde le defaut de la page.
export const CHURCHES = {
  church: {
    shape: "Romanesque Church", free: ["Bays", "Bells", ...FINISHES],
    models: {
      defaut: { title: "Église rurale du Beauvaisis", region: "Beauvaisis" },
    },
  },
  // Les planches comptent les travees.
  basilica: {
    shape: "Romanesque Basilica", free: FINISHES,
    models: {
      defaut: { title: "Basilique charpentée du Beauvaisis", region: "Beauvaisis" },
      "santi-apostoli": {
        title: "Santi Apostoli, Florence", region: "Toscane", origin: "Dehio et Bezold, pl. 66 et 72",
        sourced: {
          "Nave width": [5.9, "vide de la nef"],
          "Aisle width": [2.9, "vide des bas-côtés"],
          "Bay length": [3.45, "travée"],
          "Bays": [7, "[M] sept arcades, plan de la pl. 66"],
          "Wall thickness": [0.55, "[D] 13,9 m hors œuvre ; mur haut de 0,55 à 0,65 m"],
          "Nave wall height": [12.3, "[D] dessus de l'entrait à 12,0 m"],
          "Aisle wall height": [7.6, "[M] égout à 7,7 m, toit à 9,0 m contre la nef"],
          "Roof slope": [0.38, "21°, nef"],
          "Aisle roof slope": [0.36, "environ 20°, bas-côtés"],
          "Supports": ["Columns", "colonnes"],
          "Capital": ["Bell", "chapiteau corinthien, ici sans ses feuilles"],
          "Column diameter": [0.6, "[M] fût au pied"],
          "Capital height": [0.78, "[M] tailloir compris"],
          "Arcade springing": [5.2, "imposte des arcades"],
          "Arcade stilting": [0.175, "[D] clef des arcades à 6,8 m"],
          "Pier width": [0.6, "[M] mur entre deux arcades"],
          "Impost projection": [0.17, "[M] tailloir de 0,94 m"],
          "Apse diameter": [5.2, "[M] abside"],
          "Apse height": [6.5, "[M] imposte de l'arc de l'abside"],
          "Apse windows": [1, "[M] une fenêtre"],
          "Sanctuary steps": [2, "[M] sol relevé de 0,3 m"],
          "Aisle windows": ["No", "[M] aucune au plan de la pl. 66, ni au fond des bas-côtés sur la coupe de la pl. 72"],
          "Window width": [0.5, "[M] jour des fenêtres hautes"],
          "Window ratio": [3.5, "[M] 1,75 m de haut"],
          "Lower window ratio": [3.2, "[M] fenêtre de l'abside, 1,6 m de haut"],
          "Window splay": [1.45, "[M] cadre de 0,73 m"],
          "Clerestory sill": [9.4, "[M] appui des fenêtres hautes"],
          "Portal width": [1.7, "[M] porte centrale, plan de la pl. 66"],
          "Portal orders": [0, "[M] porte sans ressaut"],
          "Buttress projection": [0, "[M] aucun contrefort sur le plan"],
        },
        ridge: [13.9, 13.6],
        gaps: "chapiteaux sans feuillage ; demi-piles plates aux bouts des files au lieu de demi-colonnes ; arc de l'abside large de 4,7 m pour 5,2 ; fenêtre de l'abside à 4,5 m du sol pour 3,9 ; fenêtre de façade sans source ; une seule porte pour trois",
      },
      paulinzella: {
        title: "Paulinzella, église abbatiale", region: "Allemagne", origin: "Dehio et Bezold, pl. 51, 54 et 57",
        sourced: {
          "Nave width": [7.7, "vide de la nef"],
          "Aisle width": [4, "vide des bas-côtés"],
          "Bay length": [4.5, "travée"],
          "Bays": [8, "[M] huit arcades, pl. 57 ; 36 m de nef"],
          "Wall thickness": [1.1, "mur haut ; 1,0 m aux bas-côtés"],
          "Nave wall height": [17.9, "haut du mur"],
          "Aisle wall height": [9.5, "haut du mur des bas-côtés"],
          "Roof slope": [0.7, "[C] comble de la nef non coté ; pente des bas-côtés"],
          "Aisle roof slope": [0.7, "[M] 34,6° ; 36° au README"],
          "Flat ceiling": ["Yes", "plafond de bois"],
          "Supports": ["Columns", "colonnes"],
          "Capital": ["Cushion", "chapiteau cubique"],
          "Column diameter": [0.9, "fût"],
          "Capital height": [1.1, "chapiteau et tailloir"],
          "Arcade springing": [6.3, "imposte des arcades"],
          "Arcade stilting": [0.15, "[D] clef des arcades à 8,2 m"],
          "Arcade frames": ["Yes", "[M] cadres de la pl. 57"],
          "Pier width": [1, "[M] mur entre deux arcades"],
          "Impost projection": [0.1, "[M] tailloir de 1,3 m"],
          "Apse diameter": [6.3, "[M] abside principale, restituée"],
          "Apse height": [13.2, "[C] imposte de l'arc de croisée"],
          "Apse windows": [3, "[C] celles du modèle par défaut"],
          "Sanctuary steps": [2, "[C] celles du modèle par défaut"],
          "Transept": ["Yes", "croisée, bras et chœur, pl. 51 et 54"],
          "Transept projection": [5.1, "[M] 30,3 m hors œuvre d'un pignon à l'autre, pl. 54"],
          "Choir length": [8, "[M] chœur restitué, pl. 51"],
          "Crossing springing": [13.2, "imposte de l'arc de croisée ; clef à 17,0 m"],
          "Crossing set-back": [0.2, "[M] arc de 7,3 m dans une nef de 7,7 m"],
          "Transept apses": [3.2, "[M] celle du nord subsiste au plan, celle du sud est restituée"],
          "Transept windows": ["Yes", "fenêtre haute à l'ouest de chaque bras, pl. 54"],
          "Gable windows": [2, "[M] pignon sud, pl. 51"],
          "Lombard panels": ["Yes", "panneau à petits arcs, pl. 54"],
          "Window width": [1.1, "[M] jour des fenêtres hautes"],
          "Window ratio": [2.64, "sommet des fenêtres hautes à 16,4 m"],
          "Lower window ratio": [1.1, "[M] fenêtres des bas-côtés, 1,2 m de haut"],
          "Window splay": [1.35, "[M] ébrasement"],
          "Clerestory sill": [13.5, "appui des fenêtres hautes"],
          "Aisle window sill": [6.95, "[M] appui des fenêtres des bas-côtés"],
          "Portal width": [2.8, "[M] porte ouest"],
          "Portal orders": [3, "[M] environ cinq ressauts ; trois, maximum du réglage"],
          "Buttress projection": [0, "ni contrefort, ni lésène le long de la nef"],
        },
        ridge: [21.6],
        gaps: "ni avant-nef, ni tours dans les angles de la nef et du transept, ni collatéraux du chœur, ni leurs deux absides, ni l'arc qui y menait du bras nord ; porte du pignon nord remplacée par les deux fenêtres du pignon sud ; corniche au sommet des bras et impostes des arcs des bas-côtés absentes ; ni voûte d'arêtes à la dernière travée des bas-côtés, tracée en pointillé au plan ; hauteur des absidioles par convention, celle des arcades, et axe à 12,05 m de celui de la nef pour 12,2 à 12,4 ; fenêtres des bras larges de 1,1 m pour 1,2 ; abside à trois fenêtres et chœur sans fenêtre, sans source ; bas-côtés à 35° pour 36°, pente qui mettrait leur toit, solin compris, trop près des fenêtres hautes ; huit arcades comptées sur la planche, pour sept au README ; dernier support de chaque file en colonne au lieu d'une pile carrée ; écussons des chapiteaux non divisés ; fenêtres des bas-côtés larges de 1,1 m pour 0,65",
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
    shape: "Romanesque Provencal Church", free: FINISHES,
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
  church_small_gothic: {
    shape: "Gothic Small Church", free: FINISHES,
    models: {
      defaut: {
        title: "Nesles-la-Vallée", region: "Île-de-France", origin: "Dehio et Bezold, pl. 366 et 391, et Viollet-le-Duc, TRAVÉE fig. 6 et PORTE fig. 62",
        sourced: {
          "Nave width": [5.9, "[M] entraxe des piles, plan de la pl. 366"],
          "Aisle width": [3.5, "de l'axe des piles au mur ; 3,3 au nord et 3,65 au sud sur le plan"],
          "Bays": [4, "[M] quatre travées doubles, plan de la pl. 366"],
          "Bay length": [4.5, "travée double"],
          "Choir length": [6.4, "[M] travée du chœur, plan de la pl. 366"],
          "Vault crown": [11.6, "dessous des doubleaux"],
          "Vault springing": [8.2, "naissance de la voûte"],
          "Arcade springing": [3.2, "tailloir des arcades"],
          "Triforium floor": [5.6, "sol du triforium"],
          "Triforium": ["Twin arches", "deux paires d'arcs par travée double"],
          "Pier diameter": [0.65, "[M] fût, coupe de la pl. 391"],
          "Wall thickness": [0.85, "[M] mur haut, coupe de la pl. 391"],
          "Buttress projection": [0.85, "[M] plan de la pl. 366"],
          "Roof slope": [0.58, "[M] 30°, travée de Viollet-le-Duc"],
          "Roof framing": ["Yes", "fermes de la travée de Viollet-le-Duc"],
        },
        borrowed: [],
        ridge: [14.8],
        gaps: "sans la tour au sud du chœur, ni la vis de la façade, qui élargit le contrefort au nord du portail à 1,6 m contre 1,03, ni la porte du sud ; triforium sans colonnettes contre ses montants ; linteau sans corbeaux ; travées égales de 4,5 m, celle de l'est en a 5,1 ; nef et chœur plus courts de 0,8 m en tout ; bas-côtés égaux ; mur de l'abside de 0,85 m pour 0,71 ; pile à l'entrée du chœur simplifiée ; abside sans fenêtre et aussi haute que la nef, pignon nu et toits de tuile par convention",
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
  "Aisle roof slope": "pente du toit des bas-côtés",
  "Aisle wall height": "hauteur des murs des bas-côtés",
  "Aisle windows": "fenêtres des bas-côtés",
  "Aisle window sill": "appui des fenêtres des bas-côtés",
  "Apse windows": "fenêtres de l'abside",
  "Arcade frames": "cadres des arcades",
  "Arcade stilting": "surhaussement des arcades",
  "Buttress projection": "saillie des contreforts",
  "Capital height": "hauteur des chapiteaux",
  "Column diameter": "diamètre des colonnes",
  "Facade": "façade",
  "Impost projection": "saillie des tailloirs",
  "Lower window ratio": "hauteur des fenêtres basses",
  "Portal orders": "ressauts du portail",
  "Portal width": "largeur du portail",
  "Roof slope": "pente du toit",
  "Window splay": "ébrasement des fenêtres",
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
  "Choir length": "longueur du chœur",
  "Transept": "transept",
  "Transept projection": "saillie des bras du transept",
  "Crossing springing": "naissance des arcs de la croisée",
  "Crossing set-back": "retrait des arcs de la croisée",
  "Transept apses": "diamètre des absidioles",
  "Transept windows": "fenêtres des bras",
  "Gable windows": "fenêtres des pignons",
  "Lombard panels": "panneaux à petits arcs",
  "Pier diameter": "diamètre des piles",
  "Roof framing": "charpente",
  "Triforium": "triforium",
  "Nave width": "largeur de la nef",
  "Triforium floor": "sol du triforium",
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
  const marked = Object.entries(MARKS).map(([mark, label]) => [label, Object.keys(sourced).filter((id) => sourced[id][1].startsWith(mark)).map(named)])
    .filter(([, ids]) => ids.length).map(([label, ids]) => `${label} : ${ids.join(", ")}`).join(" ; ");
  const nearest = Object.entries(adapted).map(([id, value]) => `${named(id)} ${metres(value)}`).join(", ");
  const top = ridge.length === 1 ? ` ; faîte à ${metres(ridge[0])}, sans cote` : ridge[0] === ridge[1] ? "" : ` ; faîte à ${metres(ridge[0])} pour ${String(ridge[1]).replace(".", ",")}`;
  const others = borrowed?.length === 0 ? "" : borrowed
    ? `Sans cote ici, et repris de ${church.models.defaut.title} : ${borrowed.map((id) => FRENCH[id]).join(", ")}. `
    : `Les autres réglages n'ont pas de cote : ils sont au défaut${church.free.includes("Bays") ? ", ou laissés libres comme le nombre de travées" : ""}. `;
  const text = `Modèle approché, d'après ${origin}. Cotes relevées dans les sources, sauf celles-ci. ${marked.charAt(0).toUpperCase()}${marked.slice(1)}. ` +
    (nearest ? `Sans cote, et impossibles ici à leur défaut : ${nearest}, valeurs admises les plus proches du défaut. ` : "") +
    `${others}Écarts : ${gaps}${top}.`;
  return { region, text: text.replace(/ (?=[:;])/g, "\u00a0") };
}
