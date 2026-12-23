# @cg/maker-wasm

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
.\maker\package\pack.ps1              # rebâtit le module, puis empaquette
.\maker\package\pack.ps1 -SkipBuild   # empaquette maker\web tel quel
```

Prérequis : ceux de `maker/build.ps1`, plus git et Node. Résultat :
`maker/package/cg-maker-wasm-<version>.tgz`.

La version vient de `git describe` : `0.0.1` sur le tag `v0.0.1`, sinon `0.0.1-<N>-g<sha>`, avec le
suffixe `-dirty` si des sources du module sont modifiées. Deux archives de contenu différent ne
doivent pas porter la même version : le lockfile du consommateur enregistre l'empreinte de
l'archive ; si elle change, `npm ci` échoue, ou réinstalle sans rien dire l'ancien contenu s'il est
dans le cache de npm. Deux archives `-dirty` du même commit peuvent différer : ne pas les figer chez
un consommateur. `-SkipBuild` ne vérifie pas que `maker\web` correspond au commit courant : la
version porte alors le suffixe `-skipbuild`.

La base de la version est celle de `package.json`, à changer avec le tag.

## Installer

```powershell
npm install file:chemin/vers/cg-maker-wasm-<version>.tgz
```

## Charger dans le navigateur

```js
import createMakerModule from "@cg/maker-wasm";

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

`maker.wasm` est cherché à côté de `maker.js` ; `locateFile` permet de le servir d'ailleurs.

## Charger sous Node

Le module ne sait pas lire `maker.wasm` sous Node : lui fournir l'instance.

```js
import { readFileSync } from "node:fs";
import createMakerModule from "@cg/maker-wasm";

const bytes = readFileSync(new URL(import.meta.resolve("@cg/maker-wasm/maker.wasm")));
const maker = await new Promise((resolve, reject) => {
  createMakerModule({
    instantiateWasm(imports, done) {
      WebAssembly.instantiate(bytes, imports).then((r) => done(r.instance)).catch(reject);
      return {};
    },
  }).then(resolve, reject);
});
```
