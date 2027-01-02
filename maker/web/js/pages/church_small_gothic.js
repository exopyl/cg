// ===========================================================================
//  Page « Petite eglise gothique » : trois vaisseaux sans transept, derivee de la grammaire
//  gothic-small-church/v2 embarquee dans le module. Une seule forme ; la liste
//  « Modele » en change les reglages.
// ===========================================================================

import { createShell, runPage } from "../shell.js";
import { showLegend } from "../legend.js";
import { mountPrintExport } from "../print_export.js";
import { CHURCHES } from "../church_models.js";
import { mountModelList } from "../model_list.js";
import { refusalOf } from "../refusals.js";

const CHURCH = CHURCHES.church_small_gothic;
const frenchRefusal = refusalOf("church_small_gothic");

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
  pierre_taillee: "Pierre taillée : piles, arcs, nervures, portail, contreforts, corniches",
  moellon: "Moellon : murs, dehors et dedans ; dessus des voûtes",
  enduit: "Enduit : dessous des voûtains, berceaux du bout des bas-côtés",
  tuile: "Tuile : toits",
  dallage: "Dallage : sol",
  bois: "Bois : charpente, vantaux du portail",
  verre: "Verre : fenêtres",
  fer: "Fer : pentures et gonds, barlotières",
};

// Intertitres du panneau : identifiant du premier reglage de chaque groupe.
const GROUPS = [
  ["Nave width", "Plan"],
  ["Vault crown", "Hauteurs"],
  ["Triforium floor", "Triforium"],
  ["Pier diameter", "Piles, murs et contreforts"],
  ["Roof slope", "Toit"],
  ["Door leaves", "Finitions"],
  ["Segments", "Rendu"],
];

const PRINT_HELP = `
  <p class="hint-sm">Les tuiles deviennent de la géométrie, dans le fichier seulement. STL : pièce en millimètres, à l'échelle
    choisie. GLB : édifice en vraie grandeur, en mètres. 3MF : comme le STL, une couleur par matière. Détail minimal : le plus
    petit relief que l'imprimante rend.</p>
  <p class="hint-sm">Vitrages, barlotières et charpente, trop minces, sont retirés à toute échelle. Les voûtains gardent leurs
    0,12 m, soit 1,2 mm au 1/100. Le relief des pierres n'existe pas pour les murs gothiques. La pièce est faite de volumes qui
    se pénètrent : le logiciel d'impression doit les réunir.</p>`;

// Ecarts de la piece imprimee (DeriveGothicSmallChurchForPrint).
const NOTES = { "vitrages omis": "Vitrages et barlotières retirés", "charpente omise": "Charpente retirée" };
const frenchNote = (note) => NOTES[note] ?? note;

runPage(async () => {
  const ctx = await createShell({
    title: "Petite église gothique",
    subtitle: "église d'Île-de-France · voûtes sexpartites, triforium, abside à cinq pans",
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

  mountPrintExport(ctx, { frenchRefusal, stones: false, help: PRINT_HELP, frenchNote });

  for (const button of document.querySelectorAll("#views button"))
    button.addEventListener("click", () => {
      ctx.viewer.setViewDirection(VIEWS[button.dataset.view]);
      ctx.viewer.resetView();
    });

  const id = ctx.Module.createShape(CHURCH.shape);
  if (id < 0) {
    ctx.setStatus("petite église gothique absente du catalogue : module WASM antérieur à la page ?");
    return;
  }
  // La page s'ouvre sur le modele texture ; la query string l'emporte.
  ctx.Module.setParam(id, "Materials", TEXTURED);
  mountModelList(ctx, id, CHURCH);
  // Deep-link : ?modele=defaut&Glazing=0&Materials=1 (un ENUM se donne par son indice).
  ctx.setShape(id, CHURCH.shape, { deepLink: true });
});
