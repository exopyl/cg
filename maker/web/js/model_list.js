// ===========================================================================
//  Liste « Modele » d'une page d'eglise : #model, #modelRegion et #modelNote, tables de church_models.js.
// ===========================================================================

import { askedModel, CUSTOM, modelNote, modelOf, modelValues } from "./church_models.js";

// Remplit la liste, applique le modele de l'adresse (?modele=...) a la forme `id`, et tient la liste d'accord
// avec les reglages a chaque affichage. A appeler avant le premier setShape, dont la query string l'emporte.
export function mountModelList(ctx, id, church) {
  const { Module } = ctx, { shape, models } = church;
  const [list, regionLine, note] = ["model", "modelRegion", "modelNote"].map((key) => document.getElementById(key));
  const paramsOf = () => JSON.parse(Module.getParams(id));
  const defaults = paramsOf();

  for (const [name, { title, region }] of Object.entries(models))
    list.add(new Option(title.includes(region) ? title : `${title} (${region})`, name));
  const custom = new Option("Personnalisé", CUSTOM);
  custom.disabled = true;
  list.add(custom);

  const apply = (name) => {
    for (const [key, value] of Object.entries(modelValues(church, name, defaults))) Module.setParam(id, key, value);
  };
  let from = "defaut";
  ctx.onShapeShown((shown) => {
    if (shown !== id) return;
    const name = modelOf(church, paramsOf(), defaults);
    if (name !== CUSTOM) from = name;
    list.value = name;
    const { region, text } = modelNote(church, name, from);
    regionLine.textContent = region;
    note.textContent = text;
  });
  list.addEventListener("change", () => {
    const filename = document.getElementById("filename").value;
    apply(list.value);
    ctx.setShape(id, shape);
    document.getElementById("filename").value = filename;
  });

  const asked = askedModel(church, location.search);
  if (asked !== null) {
    apply(asked);
    from = asked;
  }
}
