// ===========================================================================
//  Motifs de refus des grammaires romanes et de la petite eglise gothique, en francais et sous les noms du panneau.
// ===========================================================================
//  Table et fonction pures, sans page ni module : cgwasm/tools/check_church_models.mjs les confronte aux grammaires.
//  Une page de plus : sa table ici, puis refusalOf(page) dans son script.
// ===========================================================================

// Par page : `motives`, les messages des contraintes de sa grammaire, accentues et sans autre changement ;
// `settings`, noms de la grammaire cites entre parentheses ou devant « = » -> reglages du panneau et leurs choix.
export const REFUSALS = {
  basilica: {
    motives: [
      "saillie des dosserets trop faible : la porter à 0,01 m au moins, ou les supprimer (dosseret = 0)",
      "saillie des tailloirs trop faible : la porter à 0,01 m au moins, ou les supprimer (imposte = 0)",
      "saillie des contreforts trop faible : la porter à 0,01 m au moins, ou les supprimer (saillie = 0)",
      "toit des bas-côtés trop plat : lui donner 0,2 de pente au moins, ou celle de la nef (penteBasCote = 0)",
      "piles ou colonnes trop larges pour la travée, tailloirs et bases compris : les réduire (pile, colonne, imposte) ou allonger la travée (travee)",
      "pile trop étroite pour ses dosserets : l'élargir (pile) ou les supprimer (dosseret = 0)",
      "grandes arcades plus hautes que l'appentis : les baisser (naissance, surhaussement) ou monter les murs des bas-côtés (hauteurBasCote)",
      "tailloirs trop près de l'appentis : baisser les arcades (naissance) ou monter les murs des bas-côtés (hauteurBasCote)",
      "colonnes sans tailloir : donner une saillie aux tailloirs (imposte), ou revenir aux piles (supports = piles)",
      "colonnes trop courtes : monter les arcades (naissance), amincir les colonnes (colonne) ou baisser le chapiteau (hauteurChapiteau)",
      "colonnes trop grosses pour leur tailloir : les amincir (colonne), ou élargir le tailloir (imposte), le mur entre les arcades (pile) ou l'épaisseur des murs (epaisseur)",
      "chapiteau cubique trop bas pour son tailloir : le monter (hauteurChapiteau), ou réduire le tailloir, qui déborde (imposte) du plus large du mur entre les arcades (pile) et de l'épaisseur des murs (epaisseur)",
      "fenêtres hautes prises dans l'appentis : monter leur appui (appuiHaut) ou baisser les murs des bas-côtés (hauteurBasCote)",
      "fenêtres hautes trop près des arcades : monter leur appui (appuiHaut) ou baisser les arcades (naissance, surhaussement)",
      "mur de la nef trop bas pour ses fenêtres : le monter (hauteur), ou les baisser (appuiHaut) ou les raccourcir (elancement)",
      "mur de bas-côté trop bas pour ses fenêtres : le monter (hauteurBasCote), ou les baisser (appuiBasCote) ou les raccourcir (elancementBas)",
      "appui des fenêtres des bas-côtés trop bas : le monter (appuiBasCote)",
      "fenêtre trop large pour la travée, ébrasement compris : la réduire (fenetre, ebrasement) ou allonger la travée (travee)",
      "fenêtre trop large entre deux dosserets : la réduire (fenetre, ebrasement) ou les supprimer (dosseret = 0)",
      "fenêtre trop large pour la travée entre deux contreforts : la réduire (fenetre) ou les supprimer (saillie = 0)",
      "fenêtre trop large pour le bas-côté : la réduire (fenetre, ebrasement) ou élargir le bas-côté (basCote)",
      "abside plus large que la nef, toit du chevet compris : la réduire (abside) ou élargir la nef (largeur)",
      "abside plus haute que le pignon est : la baisser (hauteurAbside) ou monter la nef (hauteur)",
      "fenêtres trop larges pour l'abside : les réduire (fenetre, ebrasement), en ôter (fenetresAbside) ou élargir l'abside (abside)",
      "fenêtre trop haute pour l'abside : la raccourcir (elancementBas) ou monter l'abside (hauteurAbside)",
      "ressauts du portail plus profonds que le mur : en ôter (ressauts) ou épaissir les murs (epaisseur)",
      "portail plus large que la nef : le réduire (portail) ou élargir la nef (largeur)",
      "portail trop large pour la façade : le réduire (portail) ou ôter des ressauts (ressauts)",
      "portail trop haut sous la fenêtre de façade : le réduire (portail) ou monter la fenêtre (appuiHaut)",
      "fenêtre de façade plus large que la nef : la réduire (fenetre, ebrasement) ou élargir la nef (largeur)",
      "fenêtres hautes ou arc de l'abside plus hauts que le plafond : monter la nef (hauteur), baisser les fenêtres (appuiHaut) ou l'abside (hauteurAbside), ou supprimer le plafond (plafond = non)",
      "fenêtre haute prise dans l'appui d'une ferme : la réduire (fenetre, ebrasement) ou la baisser (appuiHaut), ou supprimer la charpente (charpente = non)",
      "fenêtre de bas-côté prise dans l'appui d'une demi-ferme : la réduire (fenetre, ebrasement) ou la baisser (appuiBasCote), ou supprimer la charpente (charpente = non)",
      "tailloirs trop près des entraits des bas-côtés : baisser les arcades (naissance), monter les murs des bas-côtés (hauteurBasCote) ou supprimer la charpente (charpente = non)",
      "grandes arcades prises dans la muraillère des bas-côtés : les baisser (naissance, surhaussement) ou supprimer la charpente (charpente = non)",
      "cul-de-four trop bas au-dessus du sol du sanctuaire : ôter des marches (marches) ou le monter (hauteurAbside)",
      "fenêtres de l'abside trop près du sol du sanctuaire : ôter des marches (marches) ou les raccourcir (elancementBas)",
      "fenêtres hautes ou arc de l'abside plus hauts que le plafond, qu'un transept impose : monter la nef (hauteur), baisser les fenêtres (appuiHaut) ou l'abside (hauteurAbside), ou supprimer le transept (transept = non)",
      "arcs de la croisée plus hauts que le plafond : les baisser (arcCroisee), ou monter la nef (hauteur)",
      "arcs entre les bas-côtés et le transept pris dans l'appentis : monter les murs des bas-côtés (hauteurBasCote) ou baisser les arcades (naissance)",
      "absidioles trop petites : leur donner 1,5 m au moins, ou les supprimer (absidiole = 0)",
      "absidioles trop larges pour les bras du transept : les réduire (absidiole) ou allonger les bras (bras)",
      "absidioles plus hautes que l'égout du transept : les réduire (absidiole), baisser les arcades (naissance) ou monter la nef (hauteur)",
      "bras du transept trop courts pour leur fenêtre : les allonger (bras), réduire la fenêtre (fenetre, ebrasement) ou la supprimer (fenetresBras = non)",
      "fenêtres trop larges pour le pignon du transept : en ôter (fenetresPignon) ou les réduire (fenetre, ebrasement)",
      "fenêtres du pignon du transept trop près du sol ou du plafond : régler leur appui (appuiBasCote) ou leur hauteur (elancementBas), ou les supprimer (fenetresPignon = 0)",
    ],
    settings: {
      absidiole: "Transept apses", arcCroisee: "Crossing springing", bras: "Transept projection", fenetresBras: "Transept windows",
      fenetresPignon: "Gable windows", transept: "Transept",
      abside: "Apse diameter", appuiBasCote: "Aisle window sill", appuiHaut: "Clerestory sill", basCote: "Aisle width", charpente: "Roof framing",
      colonne: "Column diameter", dosseret: "Pilaster projection", ebrasement: "Window splay", elancement: "Window ratio",
      elancementBas: "Lower window ratio", epaisseur: "Wall thickness", fenetre: "Window width", fenetresAbside: "Apse windows",
      hauteur: "Nave wall height", hauteurAbside: "Apse height", hauteurBasCote: "Aisle wall height", hauteurChapiteau: "Capital height",
      imposte: "Impost projection", largeur: "Nave width", marches: "Sanctuary steps", naissance: "Arcade springing", non: "No",
      penteBasCote: "Aisle roof slope", pile: "Pier width", piles: "Piers", plafond: "Flat ceiling", portail: "Portal width",
      ressauts: "Portal orders", saillie: "Buttress projection", supports: "Supports", surhaussement: "Arcade stilting", travee: "Bay length",
    },
  },
  provence: {
    motives: [
      "niches trop peu profondes : les creuser à 0,3 m au moins, ou les supprimer (niche = 0)",
      "contreforts trop minces : leur donner 0,1 m de saillie au moins, ou les supprimer (contrefort = 0)",
      "voûte plus basse que le plein cintre : monter la clef (clef) ou baisser la naissance (imposte)",
      "moins de 0,20 m de maçonnerie entre la voûte et la tuile : monter le faîte (faite) ou baisser la clef (clef)",
      "niches trop larges entre les pilastres : les réduire (largeurNiche) ou allonger les travées (travee)",
      "niches prises dans le bandeau : les baisser (imposteNiche), les réduire (largeurNiche) ou monter la naissance du berceau (imposte)",
      "fenêtres trop larges pour la niche ou la travée : les réduire (fenetre) ou élargir les niches (largeurNiche)",
      "fenêtres prises dans le bandeau ou la corniche : les baisser (imposteNiche) ou monter le toit (faite)",
      "fenêtres trop près du sol : les raccourcir (elancement) ou les monter (imposteNiche)",
      "abside aussi large que la nef : la réduire (abside) ou élargir la nef (largeur)",
      "abside plus large que le mur est : la réduire (abside) ou épaissir les murs (murFond, niche)",
      "arc de l'abside plus haut que la naissance du berceau : baisser l'abside (hauteurAbside) ou monter le berceau (imposte)",
      "fenêtre trop large pour l'abside : la réduire (fenetre) ou élargir l'abside (abside)",
      "cul-de-four trop bas au-dessus du sol de l'abside : ôter des marches (marches) ou le monter (hauteurAbside)",
      "fenêtre de l'abside trop près de son sol : ôter des marches (marches), la raccourcir (elancement) ou monter l'abside (hauteurAbside)",
      "édifice trop petit pour le portail à colonnes : facade = nue, ou élargir la nef (largeur) et monter la voûte (clef, faite)",
    ],
    settings: {
      abside: "Apse diameter", clef: "Vault crown", contrefort: "Buttress projection", elancement: "Window ratio", facade: "Facade", faite: "Ridge height",
      fenetre: "Window width", hauteurAbside: "Apse height", imposte: "Vault springing", imposteNiche: "Niche springing", largeur: "Nave width",
      largeurNiche: "Niche width", marches: "Sanctuary steps", murFond: "Back wall thickness", niche: "Niche depth", nue: "Plain", travee: "Bay length",
    },
  },
  church_small_gothic: {
    motives: [
      "voûte plus basse que le plein cintre : la monter (hauteur), baisser sa naissance (naissance) ou rétrécir la nef (largeur)",
      "voûte trop haute pour sa largeur : la baisser (hauteur), monter sa naissance (naissance) ou élargir la nef (largeur)",
      "travée trop longue pour la largeur des bas-côtés : la raccourcir (travee) ou élargir les bas-côtés (basCote)",
      "chœur trop long pour la largeur des bas-côtés : le raccourcir (choeur) ou élargir les bas-côtés (basCote)",
      "chœur trop court pour la largeur des bas-côtés : l'allonger (choeur) ou rétrécir les bas-côtés (basCote)",
      "grandes arcades plus hautes que le sol du triforium : le monter (solTriforium), baisser les arcades (tailloir) ou raccourcir la travée (travee)",
      "voûte du bas-côté plus haute que le sol du triforium : le monter (solTriforium) ou baisser les arcades (tailloir)",
      "triforium trop bas sous la voûte : baisser son sol (solTriforium) ou monter la naissance de la voûte (naissance)",
      "sol du triforium trop haut sous la voûte : le baisser (solTriforium) ou monter la voûte et sa naissance (hauteur, naissance)",
      "appentis trop plat : monter la naissance de la voûte (naissance), raccourcir le chœur (choeur) ou rétrécir les bas-côtés (basCote)",
      "appentis de plus de 45 degrés : élargir les bas-côtés (basCote) ou baisser la naissance de la voûte (naissance)",
      "voûte du bas-côté qui touche l'appentis : monter la naissance de la voûte (naissance) ou baisser les arcades (tailloir)",
      "voûte du bas-côté du chœur qui touche l'appentis : raccourcir le chœur (choeur), baisser les arcades (tailloir) ou monter la naissance de la voûte (naissance)",
      "passage des murs boutants plus haut que l'appentis : monter la naissance de la voûte (naissance), baisser le triforium (solTriforium) ou élargir les bas-côtés (basCote)",
      "fenêtres hautes sans hauteur sous la voûte : la monter (hauteur) ou baisser sa naissance (naissance)",
      "travée trop longue pour la hauteur de la voûte : la raccourcir (travee) ou monter la voûte (hauteur)",
      "chœur trop long pour la hauteur de la voûte : le raccourcir (choeur) ou monter la voûte (hauteur)",
      "berceau du bout des bas-côtés qui touche l'appentis : rétrécir les bas-côtés (basCote), baisser les arcades (tailloir) ou monter la naissance de la voûte (naissance)",
    ],
    settings: {
      basCote: "Aisle width", choeur: "Choir length", hauteur: "Vault crown", largeur: "Nave width", naissance: "Vault springing",
      solTriforium: "Triforium floor", tailloir: "Arcade springing", travee: "Bay length",
    },
  },
};

const bare = (text) => text.normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/œ/g, "oe");

// « <categorie> (<reglage>) : <source>, l. <n> : <motif> », nue ou precedee de « réglages refusés, », en une phrase aux noms du panneau.
// Un texte d'une autre forme, ou un motif absent de la table, est rendu tel quel.
export function frenchRefusal(error, { motives, settings }) {
  const motif = /^(?:réglages refusés, )?[a-z-]+ \([^)]*\) : .*?, l\. \d+ : (.*)$/.exec(error)?.[1];
  const known = motives.find((m) => bare(m) === motif);
  if (!known) return error;
  const text = known.replace(/\([^)]*\)|\b\w+ = \w+/g, (names) => names.replace(/[A-Za-z]+/g, (name) => settings[name] ?? name)).replace(/ (?=[:;])/g, "\u00a0");
  return `${text.charAt(0).toUpperCase()}${text.slice(1)}.`;
}

// Traduction d'une page, pour createShell et mountPrintExport.
export const refusalOf = (page) => (error) => frenchRefusal(error, REFUSALS[page]);
