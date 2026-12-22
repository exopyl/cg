// ===========================================================================
//  Page « Cinq ordres » : colonnes de l'architecture classique d'apres Vignole
//  (Classical Column), donnees des cinq ordres embarquees dans le module.
// ===========================================================================

import { createShell, runPage } from "../shell.js";

runPage(async () => {
  const ctx = await createShell({
    title: "Cinq ordres",
    subtitle: "colonnes et colonnades d'après Vignole · toscan à composite",
  });

  const catalogEl = document.getElementById("catalog");

  // Catalogue de la categorie "classical" (classical_parametric_catalog.cpp),
  // liste plate, sans groupe : Classical Column et Classical Colonnade. Greek
  // Temple en est exclu : ses monuments ne sont pas des ordres, et Hephaistos
  // complet pese 1,6 M de faces. Tholos aussi : c'est un monument, et la page
  // n'affiche pas le motif d'un refus de sa grammaire (maillage vide).
  const EXCLUDED_SHAPES = new Set(["Greek Temple", "Tholos"]);
  const shapes = JSON.parse(ctx.Module.listShapes("classical"))
    .map((e) => e.name)
    .filter((name) => !EXCLUDED_SHAPES.has(name));
  for (const s of shapes) catalogEl.appendChild(new Option(s, s));

  function selectShape(name, opts) {
    ctx.destroyCurrent();
    const id = ctx.Module.createShape(name);
    if (id < 0) { ctx.setStatus("forme inconnue"); return; }
    ctx.setShape(id, name, opts);
  }

  catalogEl.addEventListener("change", () => selectShape(catalogEl.value));

  // Avertissement de la forme (shapeWarnings, wasm_api.cpp) : chapiteau d'auteur
  // sans ornement pour une colonne, nombre de faces pour une colonnade. Le texte
  // nomme sa nature, d'ou un titre neutre. Relu apres chaque affichage ; un
  // module anterieur au binding n'en a pas.
  if (typeof ctx.Module.shapeWarnings === "function") {
    ctx.onShapeShown((id) => {
      if (id < 0) return;
      const warning = ctx.Module.shapeWarnings(id);
      if (warning) ctx.banner.report(`Avertissement : ${warning}`);
      else ctx.banner.clear();
    });
  }

  // Deep-link : ?shape=Classical%20Column&Order=3 (Order : indice dans
  // Tuscan, Doric, Ionic, Corinthian, Composite).
  const wanted = new URLSearchParams(location.search).get("shape");
  const initial = shapes.includes(wanted) ? wanted : shapes[0];
  if (initial) {
    catalogEl.value = initial;
    selectShape(initial, { deepLink: true });
  } else {
    ctx.setStatus("catalogue classique vide : module WASM antérieur à la page ?");
  }
});
