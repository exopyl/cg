// Contrôle des fonctions pures de maker/web/js/print_export.js, le groupe « Export pour impression 3D »
// des pages : relief demandé au module, réponse d'un module d'une autre version, compte rendu, motifs accentués.
//
// Usage : node check_print_page.mjs
//
// Sans module ni navigateur : ce que la page en fait (messages affichés, téléchargements) n'est pas vu ici.
// Code 1 à la première différence, avec la valeur reçue.

import assert from "node:assert/strict";
import { accented, describeMatters, describeStones, reliefKind, staleModule } from "../../maker/web/js/print_export.js";

// Relief demandé : les quatre valeurs du binding exportPrint, une par état des deux cases.
assert.equal(reliefKind(false, false), "aucun");
assert.equal(reliefKind(true, false), "tuiles");
assert.equal(reliefKind(false, true), "pierres");
assert.equal(reliefKind(true, true), "tout");

// Un module d'une autre version ne rend pas de relief, ou pas celui demandé : fichier et motif sont écartés.
const KINDS = ["aucun", "tuiles", "pierres", "tout"];
for (const asked of KINDS) {
  assert.equal(staleModule({ relief: asked, bytes: new Uint8Array(84) }, asked), null, asked);
  assert.equal(staleModule({ relief: asked, refused: "motif" }, asked), null, `${asked}, refus`);
  assert.match(staleModule({ relief: asked, refused: "format inconnu : 3mf" }, asked) ?? "accepté", /pas de la même version que cette page/, "format");
  for (const other of [undefined, true, false, "", ...KINDS.filter((k) => k !== asked)])
    assert.match(staleModule({ relief: other, bytes: new Uint8Array(84) }, asked) ?? "accepté", /pas de la même version que cette page.*Ctrl\+Shift\+R/,
      `${asked} demandé, ${other} rendu`);
}

// Espaces insécables de toLocaleString ramenées à des espaces.
const plain = (text) => text.replace(/[\u00a0\u202f]/g, " ");
const stones = { count: 6819, reliefMm: 0.21, reliefBounded: false, jointMm: 0.2, jointWidened: true };
assert.equal(describeStones(undefined), "");
assert.equal(plain(describeStones(stones)), "6 819 pierres, saillie de 0,21 mm, joints des moellons de 0,20 mm, élargis au détail minimal");
assert.equal(plain(describeStones({ ...stones, reliefMm: 0.32, jointMm: 0.36, jointWidened: false })), "6 819 pierres, saillie de 0,32 mm, joints des moellons de 0,36 mm");
assert.equal(plain(describeStones({ ...stones, dressed: true })), "6 819 pierres, saillie de 0,21 mm, joints des pierres taillées de 0,20 mm, élargis au détail minimal");
assert.equal(plain(describeStones({ ...stones, reliefMm: 0.155, reliefBounded: true })),
  "6 819 pierres, saillie de 0,155 mm, joints des moellons de 0,20 mm, élargis au détail minimal. " +
  "Attention : saillie plus fine que le détail minimal, les pierres risquent de ne pas s'imprimer");

const matter = (name, label, triangles, pieces) => ({ name, label, triangles, pieces, objectTriangles: triangles });
assert.equal(describeMatters(undefined), "");
assert.equal(describeMatters([matter("", "Sans matière", 26030, 670)]), "sans matières (Materials à No) : un seul objet, gris");
assert.equal(plain(describeMatters([matter("moellon", "Moellon", 1605, 5), matter("tuile", "Tuile", 240, 1)])), "triangles par matière : Moellon 1 605, Tuile 240");
assert.equal(plain(describeMatters([matter("moellon", "Moellon", 1605, 5), matter("enduit", "Enduit", 3017, 0)])),
  "triangles par matière : Moellon 1 605, Enduit 3 017 (sans objet propre : Enduit)");

// Motifs de la bibliothèque, tels que le C++ les écrit ; celui d'une grammaire reste tel quel.
for (const [motif, shown] of [
  ["Relief des pierres : au 1/250, des joints de 0.2 mm couvriraient plus du tiers des murs ; imprimer plus grand ou ramener le detail minimal a 0.16 mm",
   "Relief des pierres : au 1/250, des joints de 0,2 mm couvriraient plus du tiers des murs ; imprimer plus grand ou ramener le détail minimal à 0,16 mm"],
  ["3MF de plus de 4 Go une fois decompresse, limite de ce format : augmenter le detail minimal ou reduire les segments",
   "3MF de plus de 4 Go une fois décompressé, limite de ce format : augmenter le détail minimal ou réduire les segments"],
  ["GLB trop lourd pour la memoire disponible : retirer le relief des pierres, augmenter le detail minimal, reduire les segments ou exporter en STL",
   "GLB trop lourd pour la mémoire disponible : retirer le relief des pierres, augmenter le détail minimal, réduire les segments ou exporter en STL"],
  ["Echelle d'impression hors de [1, 1000]", "Échelle d'impression hors de [1, 1000]"],
  ["réglages refusés, contrainte (a) : detail 0.5 mm", "réglages refusés, contrainte (a) : detail 0.5 mm"],
]) assert.equal(accented(motif), shown);

console.log("check_print_page : relief demandé, module d'une autre version, compte rendu et motifs conformes");
