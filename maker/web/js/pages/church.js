// ===========================================================================
//  Page « Eglise romane » : petite eglise rurale, derivee de la grammaire
//  romanesque-church/v2 embarquee dans le module. Une seule forme, donc pas de
//  liste.
// ===========================================================================

import { createShell, runPage } from "../shell.js";
import { showLegend } from "../legend.js";
import { mountPrintExport } from "../print_export.js";

const SHAPE = "Romanesque Church";

// Materials : 0 couleurs unies, 1 modele uni, 2 textures.
const TEXTURED = 2;

// Directions de vue, du centre vers l'oeil : +X a l'est (chevet), +Y au nord, Z
// vertical.
const VIEWS = {
  west:  { eye: [-1.6, -1.2, 0.6], up: [0, 0, 1] },
  east:  { eye: [1.5, -1.2, 0.7],  up: [0, 0, 1] },
  south: { eye: [0, -1, 0.25],     up: [0, 0, 1] },
};

// Matieres (romanesque_materials.h) : nom du materiau -> libelle et emploi.
const MATTERS = {
  pierre_taillee: "Pierre taillée : contreforts, portail et son tympan, arc, baies, corniches, bandeaux, chaînes d'angle",
  moellon: "Moellon : murs, dehors",
  enduit: "Enduit : murs et voûte, dedans",
  tuile: "Tuile : toits, faîtières et arêtiers",
  dallage: "Dallage : sol",
  bois: "Bois : charpente de la nef, vantaux, moutons des cloches, plancher et beffroi de la tour",
  verre: "Verre : fenêtres",
  fer: "Fer : pentures et gonds, barlotières, battants",
  bronze: "Bronze : cloches",
};

runPage(async () => {
  const ctx = await createShell({
    title: "Église romane",
    subtitle: "petite église rurale · nef unique, abside semi-circulaire",
    view: VIEWS.west,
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

  mountPrintExport(ctx);

  for (const button of document.querySelectorAll("#views button"))
    button.addEventListener("click", () => {
      ctx.viewer.setViewDirection(VIEWS[button.dataset.view]);
      ctx.viewer.resetView();
    });

  const id = ctx.Module.createShape(SHAPE);
  if (id < 0) {
    ctx.setStatus("église romane absente du catalogue : module WASM antérieur à la page ?");
    return;
  }
  // La page s'ouvre sur le modele texture ; la query string l'emporte.
  ctx.Module.setParam(id, "Materials", TEXTURED);
  // Deep-link : ?Belfry=1&Bays=5&Materials=1 (un ENUM se donne par son indice).
  ctx.setShape(id, SHAPE, { deepLink: true });
});
