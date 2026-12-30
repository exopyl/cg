// ===========================================================================
//  Online3DViewer : init, chargement d'un OBJ en memoire, et mise a jour EN
//  PLACE de la geometrie three.js pendant l'edition.
// ===========================================================================
//  Degrade proprement si le bundle vendor est absent (voir js/o3dv.js) : la
//  generation et les telechargements restent fonctionnels.
// ===========================================================================
import { OV, THREE, isAvailable } from "./o3dv.js";

// Cree le viewer. Les accesseurs passes en options evitent que ce module
// connaisse le DOM du panneau (couleur, fil de fer) ou l'id de la forme courante.
//
//   container      : <main> qui recoit le canvas
//   hintEl         : message centre affiche tant qu'aucun modele n'est charge
//   getModelColor  : () -> "#rrggbb" du selecteur de couleur
//   getWireframe   : () -> bool
//   onVertexColors : (bool) -> void, pour griser le selecteur quand le maillage
//                    porte ses propres couleurs (relief d'image)
//   onModelReady   : () -> void, appele apres qu'o3dv a charge un modele ; le
//                    shell y rebascule sur la geometrie non soudee (voir plus bas)
export function createViewer({
  container, hintEl, getModelColor, getWireframe, onVertexColors, onModelReady,
}) {
  let viewer = null;

  // Reference vers le maillage three.js affiche + constructeurs three (captures
  // depuis o3dv apres le premier chargement). Servent a mettre a jour la
  // geometrie EN PLACE pendant l'edition, sans repasser par le reload de fichier
  // d'o3dv (qui vide la scene / cache le canvas / recadre la camera = flickering).
  let meshRef = null, GeomCtor = null, AttrCtor = null, IdxAttrCtor = null;

  // Le maillage courant porte-t-il ses propres couleurs par sommet ? Vrai pour un
  // relief d'image (multi-materiaux) ; faux pour les formes parametriques, qui
  // restent pilotees par le color picker.
  let hasVertexColors = false;

  // Materiaux construits d'apres la table du maillage (une entree par plage
  // d'indices), et leur signature. La signature evite de RECONSTRUIRE la texture
  // a chaque image : un curseur qu'on deplace change la geometrie, pas l'image
  // source, et re-televerser plusieurs Mo de RGBA a chaque pas rendrait le
  // deplacement inutilisable.
  let ownMaterials = null;
  let ownMaterialSig = "";
  // Genre de chaque materiau construit ("texture" | "image" | "color" | "none"), garde
  // pour que le picker continue de piloter les SEULS materiaux qui n'ont pas de
  // couleur a eux.
  let ownMaterialKinds = [];
  // Materiau d'origine d'o3dv, garde comme MODELE a cloner : il porte les
  // reglages de la scene (cote eclaire, transparence), qu'on ne veut pas
  // reinventer.
  let baseMaterial = null;

  function disposeOwnMaterials() {
    if (!ownMaterials) return;
    for (const m of ownMaterials) {
      m.userData.disposed = true;
      if (m.map && m.map.dispose) m.map.dispose();
      if (m.userData.bitmap) m.userData.bitmap.close();   // rend l'image decodee
      if (m.dispose) m.dispose();
    }
    ownMaterials = null;
    ownMaterialSig = "";
    ownMaterialKinds = [];
  }

  // Empreinte bon marche d'une table de materiaux. Pour une texture on ne hache
  // PAS les millions d'octets : dimensions, taille, et un echantillon a pas
  // premier -- assez pour distinguer deux images, et en temps constant.
  function materialSignature(materials) {
    const parts = [];
    for (const m of materials) {
      if (m.kind === "texture") {
        let sum = 0;
        for (let i = 0; i < m.rgba.length; i += 997) sum = (sum + m.rgba[i]) | 0;
        parts.push(`t${m.width}x${m.height}:${m.rgba.length}:${sum}`);
      } else if (m.kind === "image") {
        let sum = 0;
        for (let i = 0; i < m.bytes.length; i += 997) sum = (sum + m.bytes[i]) | 0;
        parts.push(`i${m.name}:${m.bytes.length}:${sum}`);
      } else if (m.kind === "color") {
        parts.push(`c${m.r.toFixed(4)},${m.g.toFixed(4)},${m.b.toFixed(4)},${m.opacity ?? 1}`);
      } else {
        parts.push("n");
      }
    }
    return parts.join("|");
  }

  // Decode `desc.bytes` et pose l'image sur `material`, qui garde sa teinte moyenne
  // jusque-la, ou si le decodage echoue. L'image se repete sur les UV, dont le v
  // descend comme ses lignes : pas de retournement.
  async function loadImage(material, desc) {
    try {
      const bitmap = await createImageBitmap(new Blob([desc.bytes], { type: desc.mime }),
                                             { colorSpaceConversion: "none", premultiplyAlpha: "none" });
      if (material.userData.disposed) { bitmap.close(); return; }
      const tex = new THREE.Texture(bitmap);
      tex.flipY = false;
      // o3dv calcule et affiche en valeurs sRGB (ColorManagement coupe, sortie
      // srgb-linear) : texels tels quels, comme les couleurs unies. SRGBColorSpace les
      // assombrirait.
      tex.colorSpace = THREE.NoColorSpace;
      tex.wrapS = THREE.RepeatWrapping;
      tex.wrapT = THREE.RepeatWrapping;
      tex.magFilter = THREE.LinearFilter;
      tex.minFilter = THREE.LinearMipmapLinearFilter;
      tex.anisotropy = 8;
      tex.needsUpdate = true;
      material.userData.bitmap = bitmap;
      material.map = tex;
      material.color.set("#ffffff");   // `color` MULTIPLIE la texture
      material.needsUpdate = true;
      if (viewer) viewer.GetViewer().Render();
    } catch (e) { console.error(e); }
  }

  function buildOwnMaterials(materials) {
    const out = [];
    for (const desc of materials) {
      const m = baseMaterial ? baseMaterial.clone() : null;
      if (!m) return null;
      m.vertexColors = false;
      if (desc.kind === "texture") {
        // DataTexture et pas de flipY : ses octets commencent par la PREMIERE
        // ligne de l'image, et region_apply_planar_uvs a deja retourne le v
        // (monde vers le haut, image vers le bas). Les deux conventions se
        // rejoignent, il ne faut pas retourner une seconde fois.
        const tex = new THREE.DataTexture(
          new Uint8Array(desc.rgba), desc.width, desc.height, THREE.RGBAFormat);
        // Sans SRGBColorSpace l'image ressort delavee : three suppose du lineaire.
        tex.colorSpace = THREE.SRGBColorSpace;
        // Filtrage LINEAIRE : DataTexture prend Nearest par defaut, ce qui
        // creneleraient une photo. Pas de mipmaps, donc pas de filtre mip a regler.
        tex.magFilter = THREE.LinearFilter;
        tex.minFilter = THREE.LinearFilter;
        // Le contenu deborde de [0, 1] pour la base et le cadre, qui ont leur
        // propre materiau : le bord ne sera donc jamais echantillonne. Clamp
        // plutot que repeat, pour que ce soit vrai meme si cela changeait.
        tex.wrapS = THREE.ClampToEdgeWrapping;
        tex.wrapT = THREE.ClampToEdgeWrapping;
        tex.needsUpdate = true;
        m.map = tex;
        // BLANC obligatoire : sous three, `color` MULTIPLIE la texture.
        if (m.color) m.color.set("#ffffff");
      } else if (desc.kind === "color" || desc.kind === "image") {
        m.map = null;
        if (m.color) m.color.setRGB(desc.r, desc.g, desc.b);
        if (desc.kind === "image") loadImage(m, desc);
        if (desc.opacity < 1) {
          m.transparent = true;
          m.opacity = desc.opacity;
          m.depthWrite = false;   // ne cache pas ce qui est derriere
          // Un volume ferme : ses seules faces avant, sinon il se teinterait deux fois.
          m.side = THREE.FrontSide;
        }
      } else {
        m.map = null;
      }
      out.push(m);
    }
    return out;
  }

  function materialsOf(mesh) {
    if (!mesh || !mesh.material) return [];
    return Array.isArray(mesh.material) ? mesh.material : [mesh.material];
  }

  function applyModelColor() {
    if (!meshRef) return;
    // Le maillage porte SA table de materiaux : leurs couleurs et leurs textures
    // sont le resultat, le picker n'a rien a y ecrire -- SAUF sur les entrees
    // sans materiau, qui restent les siennes. Un maillage nodal peut melanger les
    // deux : des regions colorees et des faces qui n'ont jamais recu de materiau.
    if (ownMaterials && meshRef.material === ownMaterials) {
      const c = getModelColor();
      for (let i = 0; i < ownMaterials.length; ++i)
        if (ownMaterialKinds[i] === "none" && ownMaterials[i].color)
          ownMaterials[i].color.set(c);
      onVertexColors(true);
      if (viewer) viewer.GetViewer().Render();
      return;
    }
    // En mode vertexColors la couleur du materiau MODULE les couleurs de sommet :
    // il faut du blanc pour restituer la palette telle quelle. Le picker n'a donc
    // pas d'effet sur un relief colore (et son champ est grise via onVertexColors).
    const c = hasVertexColors ? "#ffffff" : getModelColor();
    for (const m of materialsOf(meshRef)) if (m.color) m.color.set(c);
    onVertexColors(hasVertexColors);
    if (viewer) viewer.GetViewer().Render();
  }

  function applyWireframe() {
    if (!meshRef) return;
    for (const m of materialsOf(meshRef)) m.wireframe = getWireframe();
    if (viewer) viewer.GetViewer().Render();
  }

  // Le fond du rendu est celui du THEME, lu dans la feuille de style : ecrit ici
  // en dur, il divergeait du `.viewer` qui l entoure des que l un des deux
  // changeait -- et c est arrive.
  function themeBackground() {
    const css = getComputedStyle(document.documentElement)
      .getPropertyValue("--viewer-bg").trim();
    const h = (css.startsWith("#") ? css.slice(1) : "eceef2");
    const n = h.length === 3 ? h.split("").map((c) => c + c).join("") : h;
    return new OV.RGBAColor(parseInt(n.slice(0, 2), 16),
                            parseInt(n.slice(2, 4), 16),
                            parseInt(n.slice(4, 6), 16), 255);
  }

  function applyBackground(hex) {
    if (!viewer) return;
    const h = hex.replace("#", "");
    const r = parseInt(h.slice(0, 2), 16), g = parseInt(h.slice(2, 4), 16), b = parseInt(h.slice(4, 6), 16);
    viewer.GetViewer().SetBackgroundColor(new OV.RGBAColor(r, g, b, 255));
  }

  function resetView() {
    if (!viewer || !meshRef) return;
    const V = viewer.GetViewer();
    meshRef.geometry.computeBoundingSphere();
    const s = meshRef.geometry.boundingSphere;
    if (s) { V.AdjustClippingPlanesToSphere(s); V.FitSphereToWindow(s, true); }
  }

  // Place la camera sur la direction `eye` (du centre vers l'oeil), `up` vers le haut
  // de l'ecran, a la distance courante du centre. Ne cadre pas : l'appelant enchaine
  // un updateInPlace avec refit.
  function setViewDirection({ eye, up }) {
    if (!viewer) return;
    const V = viewer.GetViewer();
    const cam = V.GetCamera();
    const c = cam.center;
    const k = Math.hypot(cam.eye.x - c.x, cam.eye.y - c.y, cam.eye.z - c.z) / Math.hypot(...eye);
    V.SetCamera(new OV.Camera(
      new OV.Coord3D(c.x + k * eye[0], c.y + k * eye[1], c.z + k * eye[2]),
      c, new OV.Coord3D(...up), cam.fov));
  }

  // Capture le maillage three.js affiche + les constructeurs three, apres qu'o3dv
  // a charge le modele. Permet ensuite les mises a jour en place.
  function captureMesh() {
    if (!viewer) return;
    try {
      // o3dv (esbuild) ne mangle pas les noms de champs : .scene est la THREE.Scene.
      const scene = viewer.GetViewer().scene;
      meshRef = null;
      scene.traverse((o) => { if (o.isMesh && !meshRef) meshRef = o; });
      if (meshRef) {
        GeomCtor = meshRef.geometry.constructor;                            // THREE.BufferGeometry
        AttrCtor = meshRef.geometry.getAttribute("position").constructor;   // THREE.Float32BufferAttribute
        // Classe de base generique (THREE.BufferAttribute) pour l'INDEX : sinon
        // Float32BufferAttribute convertirait les index en float -> index GL_FLOAT
        // -> "glDrawElements: Invalid enum" et rien ne s'affiche.
        IdxAttrCtor = Object.getPrototypeOf(AttrCtor.prototype).constructor;
        // Materiau MODELE : celui qu'o3dv vient de construire pour la scene. Les
        // notres en sont des clones, pour heriter de ses reglages plutot que de
        // les redevenner. Un rechargement de modele en fournit un neuf : les
        // materiaux derives d'un modele precedent n'ont plus lieu d'etre.
        const first = materialsOf(meshRef)[0];
        if (first && first !== baseMaterial) {
          disposeOwnMaterials();
          baseMaterial = first;
        }
      }
      // Re-applique les reglages de vue courants au materiau (frais au bootstrap).
      applyModelColor();
      applyWireframe();
      // Bootstrap : o3dv importe l'OBJ en SOUDANT les sommets coincidents -> les
      // sommets distincts caps/parois du maillage sont refusionnes, et o3dv
      // recalcule des normales lissees a travers les aretes vives -> faces plates
      // facettees/degradees. Le shell rebascule aussitot sur la geometrie meshData
      // (non soudee) + computeVertexNormals pour un rendu correct des le 1er affichage.
      if (isReady()) onModelReady();
    } catch (e) { console.error(e); }
  }

  // Vrai des que la mise a jour en place est possible.
  function isReady() {
    return !!(meshRef && GeomCtor && IdxAttrCtor);
  }

  // Chargement complet (via le pipeline o3dv) : utilise UNIQUEMENT au premier
  // affichage et aux imports de fichier. Recadre la camera sur la nouvelle
  // geometrie. C'est la seule voie qui "flicke", mais c'est une action
  // ponctuelle, pas le drag.
  //
  // Un seul chargement a la fois : un second LoadModelFromFileList pendant le
  // premier casse o3dv (innerHTML sur un noeud retire), et le viewer ne devient
  // jamais pret. Celui en vol se termine par onModelReady, qui affiche la forme
  // COURANTE par meshData : la demande ignoree n'est pas perdue.
  let loading = false;
  function bootstrap(objText) {
    if (!viewer || loading) return;
    loading = true;
    try {
      const file = new File([objText], "model.obj", { type: "text/plain" });
      viewer.LoadModelFromFileList([file]); // captureMesh() appele via onModelLoaded
      hintEl.hidden = true;
    } catch (e) {
      loading = false;
      console.error(e);
      hintEl.hidden = false;
      hintEl.textContent = "Erreur de chargement du modèle : " + e.message;
    }
  }

  // Mise a jour EN PLACE : recupere positions/indices du WASM (vues typees sur le
  // tas, copiees aussitot), reconstruit la BufferGeometry, la substitue au mesh
  // existant et re-rend. Pas de Clear, pas de reload, camera inchangee.
  // Renvoie { nv, nf, ms, materials } : stats, et table des materiaux affiches (vide
  // si le modele est uni), pour l'appelant.
  // `source` est SOIT le Module (chemin des formes : meshData(id)), SOIT une
  // fonction qui rend le meme objet -- positions / indices / colors / nv / nf.
  //
  // La seconde forme sert les pages GABARIT, dont la geometrie ne vient pas d'un
  // objet natif identifie mais du resultat d'un graphe (graphMeshData). Tout ce
  // qui suit est identique : c'est la seule ligne de cette fonction qui savait
  // d'ou venait la donnee.
  function updateInPlace(source, id, refit = false) {
    const t0 = performance.now();
    const d = typeof source === "function" ? source() : source.meshData(id);
    const positions = new Float32Array(d.positions); // copie hors du tas WASM
    // Type d'index minimal : Uint16 (UNSIGNED_SHORT, universel) tant que < 65536
    // sommets ; sinon Uint32 (UNSIGNED_INT, WebGL2). Uint32 systematique faisait
    // "GL_INVALID_ENUM: glDrawElements" sur certains contextes.
    const IndexArray = d.nv > 65535 ? Uint32Array : Uint16Array;
    const indices = new IndexArray(d.indices);

    const g = new GeomCtor();
    g.setAttribute("position", new AttrCtor(positions, 3));
    g.setIndex(new IdxAttrCtor(indices, 1)); // BufferAttribute generique (garde le type entier)

    // GROUPES ET MATERIAUX, quand la source les fournit (chemin nodal). C'est la
    // table de plages que Mesh::BuildPolygonRenderData produisait deja pour le
    // chemin VBO d'OpenGL -- un glDrawElements par materiau --, et un addGroup de
    // three est la meme notion. Elle apporte ce qu'une couleur par sommet ne
    // pouvait pas : une TEXTURE, qui n'a pas de couleur par sommet.
    const groups = Array.isArray(d.groups) ? d.groups : [];
    const materials = Array.isArray(d.materials) ? d.materials : [];
    // Il faut au moins UN materiau reel : un maillage dont aucune face n'en porte
    // -- un texte extrude, une forme -- doit rester pilote par le selecteur de
    // couleur, comme avant. Passer par les groupes le figerait sur la couleur du
    // modele d'o3dv et rendrait le selecteur inoperant.
    const useGroups = groups.length > 0 && baseMaterial !== null
      && materials.some((m) => m.kind !== "none");

    if (useGroups) {
      for (const gr of groups) g.addGroup(gr.start, gr.count, gr.material);
    } else {
      g.addGroup(0, indices.length, 0); // o3dv attend un material[] -> un groupe
    }

    // Couleurs par sommet : le repli quand la source ne decrit pas ses materiaux
    // (chemin des formes). Le materiau bascule en vertexColors et sa couleur de
    // base doit repasser en BLANC, sinon three multiplie les deux et le gris du
    // picker ternit toutes les regions.
    hasVertexColors = !useGroups
      && d.colors.length === positions.length && positions.length > 0;
    if (hasVertexColors)
      g.setAttribute("color", new AttrCtor(new Float32Array(d.colors), 3));

    // UV : indispensables des qu'un materiau porte une texture.
    if (d.uvs && d.uvs.length === (positions.length / 3) * 2)
      g.setAttribute("uv", new AttrCtor(new Float32Array(d.uvs), 2));

    // Normales du MAILLAGE quand il en fournit -- ExtrudedMeshBuilder emet des
    // blocs de sommets disjoints pour les capots et les parois, donc elles sont
    // deja franches sur les aretes vives. Sinon, on les recalcule.
    if (d.normals && d.normals.length === positions.length)
      g.setAttribute("normal", new AttrCtor(new Float32Array(d.normals), 3));
    else
      g.computeVertexNormals();

    const old = meshRef.geometry;
    meshRef.geometry = g;
    if (old && old.dispose) old.dispose();

    if (useGroups) {
      const sig = materialSignature(materials);
      if (sig !== ownMaterialSig) {
        disposeOwnMaterials();
        ownMaterials = buildOwnMaterials(materials);
        ownMaterialKinds = ownMaterials ? materials.map((m) => m.kind) : [];
        ownMaterialSig = ownMaterials ? sig : "";
      }
      if (ownMaterials) meshRef.material = ownMaterials;
    } else if (ownMaterials) {
      // Retour a un maillage sans table : on rend la main au materiau d'origine.
      meshRef.material = baseMaterial;
      disposeOwnMaterials();
    }

    for (const m of materialsOf(meshRef)) {
      if (!useGroups) m.vertexColors = hasVertexColors;
      m.wireframe = getWireframe();   // les materiaux viennent peut-etre de changer
      m.needsUpdate = true;
    }
    applyModelColor();

    const V = viewer.GetViewer();
    if (refit) {
      // Changement de forme : recadrage ANIME sur la nouvelle geometrie, sans
      // flicker (contrairement au reload de fichier). AdjustClippingPlanesToSphere
      // evite le clipping quand l'echelle change beaucoup.
      g.computeBoundingSphere();
      const sphere = g.boundingSphere; // THREE.Sphere : {center:{x,y,z}, radius}
      if (sphere) {
        V.AdjustClippingPlanesToSphere(sphere);
        V.FitSphereToWindow(sphere, true); // true = transition animee
      }
    }
    V.Render();

    return { nv: d.nv, nf: d.nf, ms: performance.now() - t0, materials: useGroups ? materials : [] };
  }

  // --- initialisation ------------------------------------------------------
  let available = false;
  if (!isAvailable) {
    hintEl.textContent = "Rendu 3D indisponible (vendor/o3dv-three.module.js manquant).";
  } else {
    try {
      viewer = new OV.EmbeddedViewer(container, {
        backgroundColor: themeBackground(),
        defaultColor: new OV.RGBColor(180, 190, 200),
        onModelLoaded: () => { loading = false; captureMesh(); },
        onModelLoadFailed: () => { loading = false; },
      });
      // Rotation libre (trackball) au lieu de l'orbite a vecteur up fixe, qui
      // "verrouille" la rotation autour de l'axe vertical.
      //
      // Reglage de CONFORT, donc non fatal : OV.NavigationMode n'existe pas dans
      // tous les bundles d'Online3DViewer. Le viewer est deja construit a ce
      // stade ; laisser l'exception remonter le declarerait indisponible alors
      // qu'il rend.
      if (OV.NavigationMode && typeof viewer.GetViewer().SetNavigationMode === "function") {
        viewer.GetViewer().SetNavigationMode(OV.NavigationMode.FreeOrbit);
      }
      available = true;
    } catch (e) {
      console.error(e);
      hintEl.textContent = "Erreur d'initialisation du viewer : " + e.message;
    }
  }

  return {
    available,
    isReady,
    bootstrap,
    updateInPlace,
    applyModelColor,
    applyWireframe,
    applyBackground,
    resetView,
    setViewDirection,
  };
}
