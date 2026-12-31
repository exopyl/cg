// ===========================================================================
//  Partage de la categorie "gothic" du catalogue entre ses pages : les
//  rosaces sur rose.html, l'eglise sur church_gothic.html, le reste sur gothic.html.
// ===========================================================================

const CHURCH = "Gothic Church";

const isRose = (name) => name.startsWith("Gothic Rose ");

const names = (Module) => JSON.parse(Module.listShapes("gothic")).map((e) => e.name);

export const roseShapes = (Module) => names(Module).filter(isRose);

export const windowShapes = (Module) => names(Module).filter((name) => !isRose(name) && name !== CHURCH);
