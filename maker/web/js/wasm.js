// ===========================================================================
//  Chargement du module WASM, partage par toutes les pages de generation.
// ===========================================================================
//  Un SEUL maker.wasm sert toutes les pages (cf. ANALYSE.md sec.15) : le noyau
//  geometrique commun domine le binaire, le decouper en un module par page le
//  dupliquerait autant de fois.
// ===========================================================================

import createMakerModule from "../maker.js";

// Bindings Embind dont l'UI depend. Verifies au demarrage : si le navigateur
// execute un maker.js/maker.wasm d'avant la derniere reconstruction, un binding
// recent est `undefined` et l'echec se produirait plus tard, silencieusement, au
// premier clic. Mieux vaut le NOMMER tout de suite.
const REQUIRED_BINDINGS = [
  "listShapes", "createShape", "createSvgExtrusion", "createImageRelief",
  "createGothicFromJson", "exportGothicJson", "getParams", "setParam",
  "gothicReport", "lastGothicLoadReport",
  "setPrintConstraints", "printConstraints", "setPrintedWidthMm", "gothicPrintReport",
  "regenerate", "exportObj", "exportGlb", "exportPrint", "meshData", "destroyShape",
  "meshDataCreased", "releaseMeshDataCreased", "shapeError", "shapeWarnings",
  "createImagePixelBlocks", "exportPixelBlocks",
  "createMicroarchFromJson", "microarchTubeReport", "microarchOrigin", "exportMicroarchObj", "exportMicroarchStl",
  // Pages GABARIT (template.html) : elles pilotent un graphe sur CETTE instance
  // -- le meme artefact porte les deux facades -- et le rendent par o3dv.
  "graphFromJson", "graphToJson", "graphEvaluate", "graphNodeInfo",
  "graphSetInt", "graphSetFloat", "graphSetBool", "graphSetString",
  "graphSetBytes", "graphExportObj", "graphExportObjZip", "graphExportGlb",
];

// Renvoie { Module, staleMessage }. `staleMessage` est non nul quand le module
// charge est plus ancien que le code JS : l'appelant l'affiche en banniere.
export async function loadModule() {
  const Module = await createMakerModule();
  const missing = REQUIRED_BINDINGS.filter((f) => typeof Module[f] !== "function");
  const staleMessage = missing.length
    ? `Module WASM obsolète (cache navigateur) : ${missing.join(", ")} absent(s). ` +
      `Rechargez avec Ctrl+Shift+R, ou relancez cgwasm\\build.ps1.`
    : null;
  return { Module, staleMessage };
}
