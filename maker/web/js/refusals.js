// ===========================================================================
//  Motifs de refus des grammaires romanes, en francais et sous les noms du panneau.
// ===========================================================================
//  Table et fonction pures, sans page ni module : cgwasm/tools/check_church_models.mjs les confronte aux grammaires.
//  Une page de plus : sa table ici, puis refusalOf(page) dans son script.
// ===========================================================================

// Par page : `motives`, les messages des contraintes de sa grammaire, accentues et sans autre changement ;
// `settings`, noms de la grammaire cites entre parentheses ou devant « = » -> reglages du panneau et leurs choix.
export const REFUSALS = {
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
};

const bare = (text) => text.normalize("NFD").replace(/[\u0300-\u036f]/g, "");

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
