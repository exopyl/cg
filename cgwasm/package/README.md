# @cg/wasm

Moteur géométrique de cg compilé en WebAssembly, avec ses types et la description de son catalogue.

| Fichier | Rôle |
|---|---|
| `maker.js`, `maker.wasm` | module Emscripten (ES6, navigateur et Web Worker) |
| `maker.d.ts` | contrat de l'API ; tout binding qui n'y figure pas est hors contrat |
| `shapes.json` | formes, paramètres, bornes, choix et valeurs par défaut |

`shapes.json` décrit chaque forme dans son état par défaut. Les bornes d'un paramètre peuvent
dépendre d'un autre (« Iterations » de « L-system » dépend de « System ») : après un `setParam`,
`getParams(id)` fait foi.

## Produire l'archive

```powershell
.\cgwasm\package\pack.ps1              # rebâtit le module, puis empaquette
.\cgwasm\package\pack.ps1 -SkipBuild   # empaquette cgwasm\dist tel quel
```

Prérequis : ceux de `cgwasm/build.ps1`, plus git et Node. Résultat :
`cgwasm/package/cg-wasm-<version>.tgz`.

La version vient de `git describe` : `0.0.1` sur le tag `v0.0.1`, sinon `0.0.1-<N>-g<sha>`, avec le
suffixe `-dirty` si des sources du module sont modifiées. Deux archives de contenu différent ne
doivent pas porter la même version : le lockfile du consommateur enregistre l'empreinte de
l'archive ; si elle change, `npm ci` échoue, ou réinstalle sans rien dire l'ancien contenu s'il est
dans le cache de npm. Deux archives `-dirty` du même commit peuvent différer : ne pas les figer chez
un consommateur. `-SkipBuild` ne vérifie pas que `cgwasm\dist` correspond au commit courant : la
version porte alors le suffixe `-skipbuild`.

La base de la version est celle de `package.json`, à changer avec le tag.

## Installer

```powershell
npm install file:chemin/vers/cg-wasm-<version>.tgz
```

## Charger dans le navigateur

```js
import createMakerModule from "@cg/wasm";

const maker = await createMakerModule();
const id = maker.createShape("Classical Column"); // -1 si le nom est inconnu
maker.setParam(id, "Order", 2);                   // enum : index dans choices
const mesh = maker.meshDataCreased(id, 30);
const positions = mesh.positions.slice();         // copier avant tout autre appel
const normals = mesh.normals.slice();
const indices = mesh.indices.slice();
maker.releaseMeshDataCreased();
if (indices.length === 0) throw new Error(maker.shapeError(id) || "maillage vide");
maker.destroyShape(id);
```

`meshDataCreased` rend aussi `groups` et `materials`, des objets JS ordinaires, sans copie à faire. `groups[i]` est
`{ start, count, material }` : une plage d'`indices`, `material` indexant `materials`. Les plages sont contiguës et
couvrent tous les indices. `materials[i]` porte `name`, vide si le matériau n'a pas de nom, et la couleur, comme pour
`graphMeshData` (`maker.d.ts`). Les deux tableaux sont vides pour une forme sans matériau, et pour « Romanesque Church »,
« Romanesque Basilica », « Romanesque Vaulted Church », « Romanesque Provencal Church », « Gothic Church », « Gothic Small Church », « Tholos » et « Greek Temple » au réglage `Materials` = `1` (`No`), qui est le défaut des deux dernières.

Les églises (« Romanesque Church », « Romanesque Vaulted Church », « Romanesque Provencal Church », « Gothic Church », « Gothic Small Church ») et la basilique ont un troisième réglage, `Materials` = `2` (`Textured`) : `uvs` porte alors deux composantes par
sommet, et chaque matériau, hors verre, fer, bronze et ardoise, est de genre `image`, un PNG à répéter (`mime`, `bytes`) et sa teinte moyenne. `uvs` est vide
autrement ; c'est une vue, à copier comme `positions`.

`maker.wasm` est cherché à côté de `maker.js` ; `locateFile` permet de le servir d'ailleurs.

## Charger sous Node

Le module ne sait pas lire `maker.wasm` sous Node : lui fournir l'instance.

```js
import { readFileSync } from "node:fs";
import createMakerModule from "@cg/wasm";

const bytes = readFileSync(new URL(import.meta.resolve("@cg/wasm/maker.wasm")));
const maker = await new Promise((resolve, reject) => {
  createMakerModule({
    instantiateWasm(imports, done) {
      WebAssembly.instantiate(bytes, imports).then((r) => done(r.instance)).catch(reject);
      return {};
    },
  }).then(resolve, reject);
});
```
