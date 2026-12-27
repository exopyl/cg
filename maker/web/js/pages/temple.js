// ===========================================================================
//  Page « Temple grec » : les trois monuments de la forme « Greek Temple »,
//  construits depuis leurs documents embarques dans le module. Une seule forme,
//  donc pas de liste.
// ===========================================================================

import { createShell, runPage } from "../shell.js";
import { showLegend } from "../legend.js";

const SHAPE = "Greek Temple";

// Reglages d'ouverture de la page (un ENUM se donne par son indice) : temple
// complet, matieres affichees.
const INITIAL = { Interior: 1, Materials: 0 };

// Directions de vue, du centre vers l'oeil : facade en -Y, Z vertical.
const VIEWS = {
  corner: { eye: [1.1, -1.7, 0.6],  up: [0, 0, 1] },
  front:  { eye: [0, -1, 0.12],     up: [0, 0, 1] },
  side:   { eye: [1, 0, 0.15],      up: [0, 0, 1] },
  below:  { eye: [0.8, -1.4, -0.4], up: [0, 0, 1] },
};

// Matieres (classical_monument_matters.h) : nom du materiau -> libelle et emploi,
// par indice de Monument (Hephaistos, Ares, Parthenon).
const MATTERS = [
  {
    marbre_pentelique: "Marbre pentélique : temple, dès la deuxième marche",
    marbre_paros: "Marbre de Paros : frises des porches, sculptées à l'origine",
    poros: "Calcaire (poros) : marche du bas et assise dessous",
  },
  {
    marbre_pentelique: "Marbre pentélique : marches et assise dessous",
  },
  {
    marbre_pentelique: "Marbre pentélique : temple, marches comprises",
    marbre_paros: "Marbre de Paros : tuiles et couvre-joints",
    pierre_piree: "Pierre du Pirée : assise sous les marches",
  },
];

// Ligne de shapeWarnings qui ne dit que le poids du maillage.
const HEAVY = /^maillage lourd : (\d+) faces/;

// Note discrete sur le poids du modele ; masquee pour un modele leger.
function showWeight(faces, interior) {
  const note = document.getElementById("weight");
  note.hidden = faces === 0;
  note.textContent = `Modèle lourd : ${(faces / 1e6).toLocaleString("fr", { maximumFractionDigits: 1 })} million${faces >= 2e6 ? "s" : ""} de faces.` +
    (interior ? " Décocher Interior l'allège." : "");
}

runPage(async () => {
  const ctx = await createShell({
    title: "Temple grec",
    subtitle: "Héphaïstéion · temple d'Arès · Parthénon",
    view: VIEWS.corner,
    creaseAngle: 22,
  });

  // Relus apres chaque affichage : l'erreur d'une generation refusee (maillage
  // vide) et le monument partiel vont en banniere, le poids du maillage dans sa
  // note. banner.report ecrit aussi dans la ligne d'etat : les statistiques d'un
  // monument affiche y sont remises.
  ctx.onShapeShown((id, materials) => {
    if (id < 0) return;
    const params = JSON.parse(ctx.Module.getParams(id));
    const value = (key) => params.find((p) => p.id === key)?.value;
    showLegend(MATTERS[value("Monument")] || {}, materials);
    const lines = ctx.Module.shapeWarnings(id).split("\n").filter(Boolean);
    showWeight(Number(lines.map((l) => HEAVY.exec(l)?.[1]).find(Boolean) ?? 0), value("Interior"));
    const error = ctx.Module.shapeError(id);
    const alerts = lines.filter((l) => !HEAVY.test(l));
    if (error) ctx.banner.report(`Erreur : ${error}`);
    else if (alerts.length) {
      const stats = document.getElementById("stats").textContent;
      ctx.banner.report(`Avertissement : ${alerts.join(" ; ")}`);
      ctx.setStatus(stats);
    } else ctx.banner.clear();
  });

  for (const button of document.querySelectorAll("#views button"))
    button.addEventListener("click", () => {
      ctx.viewer.setViewDirection(VIEWS[button.dataset.view]);
      ctx.viewer.resetView();
    });

  const id = ctx.Module.createShape(SHAPE);
  if (id < 0) {
    ctx.setStatus("temple grec absent du catalogue : module WASM antérieur à la page ?");
    return;
  }
  // Avant setShape : les reglages de l'URL ont le dernier mot.
  for (const [key, value] of Object.entries(INITIAL)) ctx.Module.setParam(id, key, value);
  // Deep-link : ?Monument=2&Interior=0 (un ENUM se donne par son indice).
  ctx.setShape(id, SHAPE, { deepLink: true });
});
