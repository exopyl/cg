// ===========================================================================
//  Page « Église gothique » : derivee de la grammaire gothic-church/v2 embarquee
//  dans le module. Une seule forme, donc pas de liste ; cinq modeles de depart.
// ===========================================================================

import { createShell, runPage } from "../shell.js";
import { showLegend } from "../legend.js";
import { mountPrintExport } from "../print_export.js";
import { LABELS, MODELS, SHAPE, frenchNote, frenchRefusal, modelNote, modelOf, modelValues } from "../gothic_church.js";

// Materials : 0 couleurs unies, 1 modele uni, 2 textures.
const TEXTURED = 2;

// Directions de vue, du centre vers l'oeil : +X a l'est (chevet), +Y au nord, Z vertical.
const VIEWS = {
  west:  { eye: [-1.6, -1.2, 0.6], up: [0, 0, 1] },
  east:  { eye: [1.5, -1.2, 0.7],  up: [0, 0, 1] },
  south: { eye: [0, -1, 0.25],     up: [0, 0, 1] },
};

// Matieres (romanesque_materials.h) : nom du materiau -> libelle et emploi.
const MATTERS = {
  pierre_taillee: "Pierre taillée : piles, arcs, nervures, remplages, culées, corniches",
  moellon: "Moellon : murs, dehors et dedans ; dessus des voûtes",
  enduit: "Enduit : dessous des voûtains",
  ardoise: "Ardoise : toits",
  dallage: "Dallage : sol",
  bois: "Bois : charpente",
  verre: "Verre : fenêtres",
  fer: "Fer : barlotières",
};

const PRINT_HELP = `
  <p class="hint-sm">STL : pièce en millimètres, à l'échelle choisie. GLB : édifice en vraie grandeur, en mètres, avec
    les réglages de la pièce imprimée. 3MF : comme le STL, une couleur par matière.</p>
  <p class="hint-sm">Règle : rien sous 0,8 mm quand c'est possible. Vitrages, barlotières et charpente sont retirés
    à toute échelle ; les voûtains sont épaissis vers le haut et le toit de la nef par-dessous, jusqu'à 0,20 m. Chaque
    écart est dit sous les boutons, avec l'épaisseur la plus faible des voûtains si elle reste sous 0,8 mm. Le modèle affiché et les exports ordinaires ne changent pas. La pièce est faite de volumes qui
    se pénètrent : le logiciel d'impression doit les réunir.</p>`;

runPage(async () => {
  const ctx = await createShell({
    title: "Église gothique",
    subtitle: "trois vaisseaux voûtés d'ogives · arcs-boutants, abside à cinq pans",
    view: VIEWS.west,
    creaseAngle: 22,
    labels: LABELS,
    frenchRefusal,
  });
  const { Module } = ctx;

  const id = Module.createShape(SHAPE);
  if (id < 0) {
    ctx.setStatus("église gothique absente du catalogue : module WASM antérieur à la page ?");
    return;
  }
  const paramsOf = () => JSON.parse(Module.getParams(id));
  const defaults = paramsOf();
  const model = document.getElementById("model");
  let from = "courant";

  // La grammaire refuse certaines combinaisons de reglages : le maillage est alors vide, et shapeError en nomme la cause.
  ctx.onShapeShown((shown, materials) => {
    if (shown < 0) return;
    showLegend(MATTERS, materials);
    model.value = modelOf(paramsOf(), defaults);
    if (Object.hasOwn(MODELS, model.value)) from = model.value;
    const note = modelNote(model.value, from, paramsOf().some((p) => p.id === "West front" && p.value === 1));
    document.getElementById("modelRegion").textContent = note.region;
    document.getElementById("modelNote").textContent = note.text;
    const error = Module.shapeError(shown);
    if (error) ctx.banner.report(`Réglages refusés : ${frenchRefusal(error)}`);
    else ctx.banner.clear();
  });

  mountPrintExport(ctx, { reliefs: false, help: PRINT_HELP, frenchNote, frenchRefusal });

  for (const button of document.querySelectorAll("#views button"))
    button.addEventListener("click", () => {
      ctx.viewer.setViewDirection(VIEWS[button.dataset.view]);
      ctx.viewer.resetView();
    });

  const apply = (name) => {
    for (const [key, value] of Object.entries(modelValues(name, defaults))) Module.setParam(id, key, value);
    from = name;
  };
  model.addEventListener("change", () => {
    const filename = document.getElementById("filename").value;
    apply(model.value);
    ctx.setShape(id, SHAPE);
    document.getElementById("filename").value = filename;
  });

  // Deep-link : ?modele=elance&Bays=5&Glazing=0 (un ENUM se donne par son indice).
  Module.setParam(id, "Materials", TEXTURED);
  const asked = new URLSearchParams(location.search).get("modele");
  if (Object.hasOwn(MODELS, asked ?? "")) apply(asked);
  ctx.setShape(id, SHAPE, { deepLink: true });
});
