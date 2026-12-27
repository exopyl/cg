// ===========================================================================
//  Page « Tholos » : temple rond de Vitruve, derive de la grammaire tholos/v2
//  embarquee dans le module. Une seule forme, donc pas de liste.
// ===========================================================================

import { createShell, runPage } from "../shell.js";
import { showLegend } from "../legend.js";

const SHAPE = "Tholos";

// Reglages d'ouverture de la page (un ENUM se donne par son indice) : Peripteros a
// toit conique, matieres affichees. Les defauts de la forme (Monopteros a coupole,
// modele uni) restent ceux de la grammaire.
const INITIAL = { Type: 1, Roof: 1, Materials: 0 };

// Matieres (shape_grammar_tholos.h) : nom du materiau -> libelle et emploi.
const MATTERS = {
  pierre_taillee: "Pierre taillée : marches, piédestaux, mur dehors",
  dallage: "Dallage : sol",
  marbre: "Marbre : colonnes, entablement, autel, fleuron",
  enduit: "Enduit : mur dedans, plafonds",
  tuile: "Tuile : toits",
};

runPage(async () => {
  const ctx = await createShell({
    title: "Tholos",
    subtitle: "temple rond de Vitruve · monoptère ou périptère",
    view: { eye: [1, -2.4, 0.7], up: [0, 0, 1] },   // axe du temple : Z
    creaseAngle: 22,
  });

  // La grammaire refuse certaines combinaisons de reglages : le maillage est alors
  // vide, et shapeError en nomme la cause. Relu apres chaque affichage.
  ctx.onShapeShown((id, materials) => {
    if (id < 0) return;
    showLegend(MATTERS, materials);
    const error = ctx.Module.shapeError(id);
    if (error) ctx.banner.report(`Erreur : ${error}`);
    else ctx.banner.clear();
  });

  const id = ctx.Module.createShape(SHAPE);
  if (id < 0) {
    ctx.setStatus("tholos absente du catalogue : module WASM antérieur à la page ?");
    return;
  }
  // Avant setShape : les reglages de l'URL ont le dernier mot.
  for (const [key, value] of Object.entries(INITIAL)) ctx.Module.setParam(id, key, value);
  // Deep-link : ?Type=0&Roof=0&Columns=8 (un ENUM se donne par son indice).
  ctx.setShape(id, SHAPE, { deepLink: true });
});
