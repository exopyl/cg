// ===========================================================================
//  Partage de la categorie "gothic" du catalogue entre ses deux pages : les
//  rosaces sur rose.html, le reste sur gothic.html.
// ===========================================================================

const isRose = (name) => name.startsWith("Gothic Rose ");

const names = (Module) => JSON.parse(Module.listShapes("gothic")).map((e) => e.name);

export const roseShapes = (Module) => names(Module).filter(isRose);

export const windowShapes = (Module) => names(Module).filter((name) => !isRose(name));
