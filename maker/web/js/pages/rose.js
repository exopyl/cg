// ===========================================================================
//  Page « Rosace gothique » : rose a zones (Gothic Rose Zones) et rose a roue
//  (Gothic Rose Window), derivees de grammaires embarquees dans le module.
// ===========================================================================

import { createShell, runPage } from "../shell.js";
import { roseShapes } from "../gothic_catalog.js";

const DEFAULT_SHAPE = "Gothic Rose Zones";

runPage(async () => {
  const ctx = await createShell({
    title: "Rosace gothique",
    subtitle: "rose à zones · rose à roue",
  });

  const catalogEl = document.getElementById("catalog");
  const hints = document.querySelectorAll("[data-shape]");

  const shapes = roseShapes(ctx.Module);
  for (const s of shapes) catalogEl.appendChild(new Option(s, s));

  function selectShape(name, opts) {
    ctx.destroyCurrent();
    for (const h of hints) h.hidden = h.dataset.shape !== name;
    const id = ctx.Module.createShape(name);
    if (id < 0) { ctx.setStatus("forme inconnue"); return; }
    ctx.setShape(id, name, opts);
  }

  catalogEl.addEventListener("change", () => selectShape(catalogEl.value));

  // Une rose hors de son domaine faisable rend un maillage vide, et shapeError en
  // nomme la cause. Relu apres chaque affichage.
  ctx.onShapeShown((id) => {
    if (id < 0) return;
    const error = ctx.Module.shapeError(id);
    const warning = error ? "" : ctx.Module.shapeWarnings(id);
    if (error) ctx.banner.report(`Erreur : ${error}`);
    else if (warning) ctx.banner.report(`Avertissement : ${warning}`);
    else ctx.banner.clear();
  });

  // Deep-link : ?shape=Gothic%20Rose%20Zones&Inner%20count=16
  const wanted = new URLSearchParams(location.search).get("shape");
  const initial = [wanted, DEFAULT_SHAPE, shapes[0]].find((name) => shapes.includes(name));
  if (initial) {
    catalogEl.value = initial;
    selectShape(initial, { deepLink: true });
  } else {
    ctx.setStatus("aucune rosace au catalogue : module WASM antérieur à la page ?");
  }
});
