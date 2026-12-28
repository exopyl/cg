/**
 * Contrat du module maker (maker.js + maker.wasm), pont Embind de cgwasm/wasm_api.cpp.
 *
 * Seules les fonctions déclarées ici font partie du contrat. Le module expose
 * d'autres bindings (extrusion SVG, texte 3D, relief d'image, graphe, exports
 * OBJ/GLB/STL, garde d'impression, `FS`, `ccall`, `cwrap`) : ils sont hors
 * contrat et peuvent changer sans préavis.
 *
 * Ces types ne dépendent pas de la bibliothèque DOM de TypeScript.
 */

/** Catégories du catalogue. Une forme appartient à une seule. */
export type MakerShapeCategory = "parametric" | "gothic" | "classical" | "romanesque";

/** Élément du tableau JSON rendu par `listShapes`. */
export interface MakerShapeEntry {
  /** Clé de `createShape`, unique toutes catégories confondues. */
  name: string;
  /** Regroupement d'affichage. */
  group: string;
}

interface MakerParamBase {
  /** Clé de `setParam` et `setParamString`, distincte au sein d'une forme. */
  id: string;
  /** Libellé d'affichage ; peut changer, contrairement à `id`. */
  name: string;
}

/** Domaine d'un paramètre, selon son type. */
export interface MakerNumberDomain {
  type: "int" | "float";
  min: number;
  max: number;
}
export interface MakerBoolDomain {
  type: "bool";
}
export interface MakerStringDomain {
  type: "string";
  /** Indice de présentation : la valeur peut tenir sur plusieurs lignes. */
  multiline: boolean;
}
export interface MakerEnumDomain {
  type: "enum";
  /** Libellés ; la valeur du paramètre est un index dans ce tableau. */
  choices: string[];
}

/**
 * Élément du tableau JSON rendu par `getParams`. Les flottants sont écrits avec
 * 6 chiffres significatifs.
 */
export type MakerParam =
  | (MakerParamBase & MakerNumberDomain & { value: number })
  | (MakerParamBase & MakerBoolDomain & { value: boolean })
  | (MakerParamBase & MakerStringDomain & { value: string })
  | (MakerParamBase & MakerEnumDomain & { value: number });

/** Paramètre dans shapes.json : `MakerParam` dont `value` est nommé `default`. */
export type MakerParamSpec =
  | (MakerParamBase & MakerNumberDomain & { default: number })
  | (MakerParamBase & MakerBoolDomain & { default: boolean })
  | (MakerParamBase & MakerStringDomain & { default: string })
  | (MakerParamBase & MakerEnumDomain & { default: number });

export interface MakerShapeSpec {
  name: string;
  category: MakerShapeCategory;
  group: string;
  params: MakerParamSpec[];
}

/**
 * Contenu de shapes.json : chaque forme telle que `createShape` la rend.
 *
 * Il décrit l'état PAR DÉFAUT. Les bornes d'un paramètre peuvent dépendre de la
 * valeur d'un autre (« Iterations » de « L-system » dépend de « System ») : après
 * un `setParam`, `getParams(id)` fait foi.
 *
 * TypeScript infère `type: string` pour un JSON importé : le convertir par
 * `shapes as unknown as MakerShapesDocument`.
 */
export interface MakerShapesDocument {
  schema: "maker-shapes/v1";
  /** Version du paquet. */
  version: string;
  shapes: MakerShapeSpec[];
}

/**
 * Géométrie en vues sur le tas WebAssembly.
 *
 * Les vues sont à COPIER (`slice()`) avant tout autre appel au module : l'appel
 * suivant de la même fonction réutilise leurs tampons, et toute allocation peut
 * agrandir le tas, ce qui détache les vues.
 */
interface MakerMeshViews {
  /** 3 × `nv` coordonnées : x, y, z par sommet. */
  positions: Float32Array;
  /** 3 × `nf` index de sommets. */
  indices: Uint32Array;
  /** Nombre de sommets. */
  nv: number;
  /** Nombre de triangles ; 0 si la génération a échoué ou si l'id est inconnu. */
  nf: number;
}

export interface MakerMeshData extends MakerMeshViews {
  /** 3 × `nv` composantes RVB dans [0, 1], ou vide si le maillage n'a pas de couleurs propres. */
  colors: Float32Array;
}

export interface MakerCreasedMeshData extends MakerMeshViews {
  /** 3 × `nv` composantes : une normale par sommet. */
  normals: Float32Array;
  /** 2 × `nv` coordonnées de texture (u à droite, v vers le bas), ou vide si le maillage n'en a pas. */
  uvs: Float32Array;
  /** Plages d'index par matériau ; vide pour un maillage sans matériau. */
  groups: MakerMaterialGroup[];
  /** Matériau de chaque plage. */
  materials: MakerMaterial[];
}

/** `count` index à partir de `start`, du matériau `materials[material]`. */
export interface MakerMaterialGroup {
  start: number;
  count: number;
  material: number;
}

/**
 * Couleurs et texels en sRGB ; composantes de couleur dans [0, 1]. `image` : fichier PNG ou
 * JPEG, à répéter sur les `uvs`, et sa teinte moyenne.
 */
export type MakerMaterial = { name?: string } & (
  | { kind: "color"; r: number; g: number; b: number }
  | { kind: "texture"; width: number; height: number; rgba: Uint8Array }
  | { kind: "image"; mime: string; bytes: Uint8Array; r: number; g: number; b: number }
  | { kind: "none" }
);

/** Module instancié. Les fonctions rendant du JSON rendent une chaîne à passer à `JSON.parse`. */
export interface MakerModule {
  /** JSON `MakerShapeEntry[]` d'une catégorie ; "" rend tout le catalogue, une catégorie inconnue rend `[]`. */
  listShapes(category: MakerShapeCategory | ""): string;

  /** Crée une forme et rend son id, ou -1 si le nom est inconnu. À libérer par `destroyShape`. */
  createShape(name: string): number;

  /** Libère la forme ; sans effet si l'id est inconnu. */
  destroyShape(id: number): void;

  /** JSON `MakerParam[]` dans l'état courant de la forme ; `[]` si l'id est inconnu. */
  getParams(id: number): string;

  /**
   * Écrit un paramètre int, float, bool (0 = faux) ou enum (index dans `choices`).
   * Rend `false` sans rien écrire si l'id ou le paramètre est inconnu, si le
   * paramètre est textuel, ou si la valeur n'est pas finie en simple précision.
   *
   * La valeur n'est PAS contrôlée contre `min`, `max` ou `choices` : c'est à
   * l'appelant de la borner. La génération peut la ramener dans son domaine.
   * Ne régénère pas le maillage : `meshData` et `meshDataCreased` le font.
   */
  setParam(id: number, paramId: string, value: number): boolean;

  /** Écrit un paramètre textuel ; `false` si l'id ou le paramètre est inconnu, ou s'il n'est pas textuel. */
  setParamString(id: number, paramId: string, value: string): boolean;

  /** Régénère la forme et rend son maillage, sans normales. Vues à copier avant tout autre appel. */
  meshData(id: number): MakerMeshData;

  /**
   * Régénère la forme et rend un maillage prêt à l'ombrage : sommets dédoublés
   * aux arêtes d'angle supérieur à `angleDeg` (degrés, borné à [0, 180] ; 22 si
   * la valeur n'est pas finie) et normales. Vues à copier avant tout autre
   * appel, puis tampons à rendre par `releaseMeshDataCreased`.
   */
  meshDataCreased(id: number, angleDeg: number): MakerCreasedMeshData;

  /** Rend au tas les tampons de `meshDataCreased` ; ses vues sont invalides ensuite. */
  releaseMeshDataCreased(): void;

  /**
   * Cause d'échec de la dernière génération ; "" si elle a réussi, si l'id est
   * inconnu ou si la forme ne rend pas d'erreur. Contrôler aussi `nf > 0`.
   */
  shapeError(id: number): string;

  /** Avertissements de la dernière génération, un par ligne ; "" s'il n'y en a pas. */
  shapeWarnings(id: number): string;

  /** Taille du tas WebAssembly en octets ; ne décroît jamais. */
  heapSizeBytes(): number;

  /** Octets alloués dans le tas à cet instant. */
  heapUsedBytes(): number;
}

/** Imports à passer tels quels à `WebAssembly.instantiate`. */
export type MakerWasmImports = Record<string, Record<string, any>>;

export interface MakerModuleOptions {
  /**
   * Remplace le chargement de maker.wasm. Appeler `done` avec l'instance créée
   * à partir de `imports` ; la valeur rendue est ignorée. Nécessaire sous Node,
   * où le module ne sait pas lire le fichier.
   *
   * Un échec n'atteint pas la promesse de la fabrique, qui reste en attente :
   * à l'appelant de le propager.
   */
  instantiateWasm?(imports: MakerWasmImports, done: (instance: { readonly exports: object }) => void): object;

  /** Rend l'URL de `path` ("maker.wasm"). Par défaut, le fichier voisin de maker.js. */
  locateFile?(path: string, scriptDirectory: string): string;
}

/** Instancie le module. Chaque appel crée une instance et un tas indépendants. */
export default function createMakerModule(options?: MakerModuleOptions): Promise<MakerModule>;
