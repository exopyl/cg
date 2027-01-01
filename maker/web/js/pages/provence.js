// ===========================================================================
//  Page « Eglise provencale » : nef unique, derivee de la grammaire
//  romanesque-provence/v2 embarquee dans le module. Une seule forme ; la liste
//  « Modele » en change les reglages.
// ===========================================================================

import { createShell, runPage } from "../shell.js";
import { showLegend } from "../legend.js";
import { mountPrintExport } from "../print_export.js";
import { CHURCHES } from "../church_models.js";
import { mountModelList } from "../model_list.js";
import { refusalOf } from "../refusals.js";

const CHURCH = CHURCHES.provence;
const frenchRefusal = refusalOf("provence");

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
  pierre_taillee: "Pierre taillée : murs, voûte, doubleaux, façade, contreforts, corniches, crête du toit",
  enduit: "Enduit : abside, dedans",
  tuile: "Tuile : toits",
  dallage: "Dallage : sol, marches",
  bois: "Bois : vantaux du portail",
  verre: "Verre : fenêtres, oculus",
  fer: "Fer : pentures et gonds, barlotières",
};

// Intertitres du panneau : identifiant du premier reglage de chaque groupe.
const GROUPS = [
  ["Nave width", "Plan"],
  ["Vault springing", "Voûte et toit"],
  ["Niche depth", "Murs et niches"],
  ["Pilaster projection", "Pilastres et contreforts"],
  ["Apse diameter", "Abside"],
  ["Window width", "Fenêtres"],
  ["Facade", "Façade et finitions"],
  ["Segments", "Rendu"],
];

runPage(async () => {
  const ctx = await createShell({
    title: "Église provençale à nef unique",
    subtitle: "église de Provence · berceau sur doubleaux, abside semi-circulaire",
    view: VIEWS.west,
    creaseAngle: 22,
    labels: Object.fromEntries(GROUPS.map(([id, section]) => [id, { section }])),
    frenchRefusal,
  });

  // La grammaire refuse certaines combinaisons de reglages : le maillage est alors
  // vide, et shapeError en nomme la cause. Relu apres chaque affichage.
  ctx.onShapeShown((id, materials) => {
    if (id < 0) return;
    showLegend(MATTERS, materials);
    const error = ctx.Module.shapeError(id);
    if (error) ctx.banner.report(`Réglages refusés : ${frenchRefusal(error)}`);
    else ctx.banner.clear();
  });

  mountPrintExport(ctx, { frenchRefusal });

  for (const button of document.querySelectorAll("#views button"))
    button.addEventListener("click", () => {
      ctx.viewer.setViewDirection(VIEWS[button.dataset.view]);
      ctx.viewer.resetView();
    });

  const id = ctx.Module.createShape(CHURCH.shape);
  if (id < 0) {
    ctx.setStatus("église provençale absente du catalogue : module WASM antérieur à la page ?");
    return;
  }
  // La page s'ouvre sur le modele texture ; la query string l'emporte.
  ctx.Module.setParam(id, "Materials", TEXTURED);
  mountModelList(ctx, id, CHURCH);
  // Deep-link : ?modele=montmajour&Bays=4&Materials=1 (un ENUM se donne par son indice).
  ctx.setShape(id, CHURCH.shape, { deepLink: true });
});
