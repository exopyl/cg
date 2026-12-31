// ===========================================================================
//  Chrome commun aux pages de generation : panneau, viewer, cycle de vie de la
//  forme courante.
// ===========================================================================
//  Chaque page (formes / gothique / relief / SVG) ne declare dans son HTML que
//  ses propres controles, dans <div id="pageControls">. Le shell injecte tout le
//  reste AUTOUR : en-tete, banniere, panneau de parametres, section Vue, footer
//  d'export. Sans bundler ni templating, c'est ce qui evite de dupliquer 40
//  lignes de HTML dans quatre fichiers.
// ===========================================================================

import { loadModule } from "./wasm.js";
import { createBanner, createFileInputs } from "./ui.js";
import { createViewer } from "./viewer.js";
import { buildPanel } from "./panel.js";
import { downloadObj, downloadGlb, downloadStl, reportExportVerdict } from "./exporters.js";

const el = (id) => document.getElementById(id);

// Amorce d'o3dv quand la forme n'a pas d'OBJ texte : un triangle, remplace par
// meshData des que le modele est charge.
const PLACEHOLDER_OBJ = "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n";

// Cree le shell : charge le module WASM, monte le panneau, initialise le viewer.
// Renvoie un contexte imperatif que la page utilise pour ses propres controles.
//
//   view        : { eye, up }, direction de vue initiale (setViewDirection) ; sans
//                 elle, celle d'o3dv, pour une forme dont Y est la verticale
//   creaseAngle : en degres ; affiche avec des sommets dedoubles aux aretes plus
//                 vives que cet angle (meshDataCreased), unie ou a materiaux ; sans
//                 lui, meshData et des normales lissees
//   labels      : textes du panneau, par identifiant de parametre (buildPanel)
//   frenchRefusal : motif de shapeError -> phrase affichee quand un export est refuse
export async function createShell({ title, subtitle, view = null, creaseAngle = null, labels = {}, frenchRefusal = (motif) => motif }) {
  const panel = el("panel");
  const pageControls = el("pageControls");

  // --- injection du chrome -------------------------------------------------
  const header = document.createElement("header");
  header.innerHTML =
    `<a class="back" href="./index.html">← maker</a>` +
    `<h1></h1><p class="sub"></p>`;
  header.querySelector("h1").textContent = title;
  header.querySelector(".sub").textContent = subtitle;

  const banner = document.createElement("div");
  banner.className = "banner";
  banner.hidden = true;

  const paramsSection = document.createElement("section");
  paramsSection.className = "group";
  paramsSection.innerHTML = `<div class="lbl">Paramètres</div><div id="params"></div>`;

  const viewSection = document.createElement("section");
  viewSection.className = "group";
  viewSection.innerHTML = `
    <div class="lbl">Vue</div>
    <div class="ctrlrow"><span>Couleur du modèle</span><input type="color" id="modelColor" value="#b4bec8"></div>
    <div class="ctrlrow"><span>Couleur du fond</span><input type="color" id="bgColor" value="#14161a"></div>
    <div class="ctrlrow"><label for="wireframe">Fil de fer</label><input type="checkbox" id="wireframe"></div>
    <button id="resetView">Recentrer la vue</button>`;

  const footer = document.createElement("footer");
  footer.innerHTML = `
    <div id="stats" class="stats">—</div>
    <div class="lbl">Export</div>
    <input type="text" id="filename" value="maker" placeholder="nom du fichier" spellcheck="false">
    <div class="btnrow">
      <button id="downloadObjBtn" disabled>OBJ</button>
      <button id="downloadGlbBtn" disabled>GLB</button>
      <button id="downloadStlBtn" disabled>STL</button>
    </div>
    <div id="footerExtras"></div>`;

  // En-tete et banniere AVANT les controles de la page, parametres / vue / export
  // APRES : l'ordre visuel du panneau est fixe par le shell, pas par chaque page.
  panel.prepend(banner);
  panel.prepend(header);
  pageControls.after(paramsSection);
  paramsSection.after(viewSection);
  panel.append(footer);

  // --- references ---------------------------------------------------------
  const paramsEl        = el("params");
  const statsEl         = el("stats");
  const filenameInput   = el("filename");
  const modelColorInput = el("modelColor");
  const bgColorInput    = el("bgColor");
  const wireframeInput  = el("wireframe");
  const hintEl          = el("viewerHint");
  const exportBtns      = [el("downloadObjBtn"), el("downloadGlbBtn"), el("downloadStlBtn")];

  const setStatus = (text) => { statsEl.textContent = text; };
  const bnr   = createBanner(banner, setStatus);
  const files = createFileInputs(bnr);

  // --- etat ---------------------------------------------------------------
  let Module = null;
  let currentId = -1;   // id de l'objet natif courant

  // --- viewer -------------------------------------------------------------
  const viewer = createViewer({
    container: el("viewer"),
    hintEl,
    getModelColor: () => modelColorInput.value,
    getWireframe:  () => wireframeInput.checked,
    // Grise le picker quand il ne peut rien changer (maillage multi-couleurs).
    onVertexColors: (has) => {
      modelColorInput.disabled = has;
      modelColorInput.title = has
        ? "Le modèle porte ses propres couleurs (une par région)"
        : "";
    },
    // o3dv importe l'OBJ en SOUDANT les sommets coincidents (normales lissees a
    // travers les aretes vives = faces plates facettees). On rebascule aussitot
    // sur la geometrie meshData, non soudee.
    onModelReady: () => {
      if (currentId < 0) return;
      if (view) viewer.setViewDirection(view);
      refresh(currentId, true);
    },
  });

  if (!viewer.available) {
    bnr.reportHtml(
      "Online3DViewer introuvable. Place <code>o3dv-three.module.js</code> dans " +
      "<code>maker/web/vendor/</code> pour activer le rendu 3D " +
      "(voir <code>vendor/README.md</code> pour le régénérer). " +
      "Le panneau et la génération restent fonctionnels (télécharge l'OBJ).");
  }

  // Appeles apres chaque affichage de la forme courante (meshData ou amorcage), avec
  // son id et la table des materiaux affiches (vide a l'amorcage et pour un modele
  // uni) : une page y lit ce que la reconstruction a rapporte.
  const shownHooks = [];
  function shown(materials = []) {
    for (const f of shownHooks) f(currentId, materials);
  }

  // Reconstruit la forme `id`, l'affiche en place, puis ecrit ses statistiques. Les
  // tampons de meshDataCreased sont rendus au tas une fois copies par updateInPlace.
  //
  // Le premier maillage non vide est toujours cadre : une forme dont la premiere
  // generation est refusee ne donne rien a cadrer.
  //
  // Exception (tas WASM epuise par un maillage trop lourd) : la banniere le dit, le
  // modele precedent reste affiche, et les crochets onShapeShown ne sont pas appeles.
  let framed = false, updateFailed = false;
  function refresh(id, refit) {
    let s;
    try {
      s = creaseAngle === null
        ? viewer.updateInPlace(Module, id, refit || !framed)
        : viewer.updateInPlace(
            () => ({ ...Module.meshDataCreased(id, creaseAngle), colors: [] }), id, refit || !framed);
    } catch (e) {
      console.error(e);
      updateFailed = true;
      bnr.report("Affichage non mis à jour : modèle trop lourd pour la mémoire disponible, " +
                 "ou génération en échec. Réduis la finesse ou le nombre d'éléments.");
      return;
    } finally {
      if (creaseAngle !== null) Module.releaseMeshDataCreased();
    }
    if (s && s.nf > 0) framed = true;
    if (updateFailed) { updateFailed = false; bnr.clear(); }
    showStats(s);
  }

  function showStats(s) {
    if (s) statsEl.textContent = `${s.nv} sommets · ${s.nf} faces · ${s.ms.toFixed(1)} ms`;
    shown(s ? s.materials : []);
  }

  // --------------------------------------------------------------------------
  // Mise a jour pendant l'edition : coalescee sur requestAnimationFrame (au plus
  // une par frame). En place si le mesh est deja capture, sinon amorcage.
  // --------------------------------------------------------------------------
  let rafPending = false, rafFallback = 0;
  function scheduleUpdate() {
    if (rafPending) return;
    rafPending = true;

    const run = () => {
      if (!rafPending) return;        // deja execute par l'autre voie
      rafPending = false;
      clearTimeout(rafFallback);
      if (currentId < 0) return;
      if (viewer.isReady()) refresh(currentId, false); // drag : pas de recadrage
      else firstRender(currentId);
    };

    requestAnimationFrame(run);
    // Filet de securite : rAF ne se declenche PAS dans un onglet masque ou
    // occulte. Sans lui, un seul rAF avale son tour, rafPending reste true pour
    // toujours et TOUTE mise a jour ulterieure est silencieusement ignoree -- l'UI
    // repond aux sliders mais le modele ne bouge plus jamais.
    rafFallback = setTimeout(run, 250);
  }

  // Amorcage (premier affichage, ou import) : reload complet via o3dv, qui
  // recadre la camera et permet a captureMesh() de recuperer le mesh three.js +
  // ses constructeurs. Ensuite tout passe par updateInPlace().
  //
  // Sans OBJ d'amorcage (regenerate rend "" : forme trop lourde pour un OBJ texte, ou
  // sans maillage), ou avec un OBJ sans face (forme vide, qu'o3dv refuse d'importer), o3dv
  // est amorce sur un triangle ; onModelReady bascule aussitot sur meshData, avec
  // recadrage.
  function firstRender(id) {
    const obj = Module.regenerate(id);
    if (obj === "" || !/^f /m.test(obj)) {
      statsEl.textContent = "—";
      viewer.bootstrap(PLACEHOLDER_OBJ);
    } else {
      const v = (obj.match(/^v /gm) || []).length;
      const f = (obj.match(/^f /gm) || []).length;
      statsEl.textContent = `${v} sommets · ${f} faces`;
      viewer.bootstrap(obj);
    }
    shown();
  }

  // Affiche la forme `id` : en place (avec recadrage anime) si le viewer est deja
  // amorce -> aucun flicker au changement de forme ; sinon amorcage initial.
  //
  // bootstrap : imports (JSON/SVG/image) -> reload o3dv complet, qui recadre la
  // camera de facon fiable meme sur un gros saut d'echelle (le refit anime de
  // updateInPlace ne fit pas correctement cube~1 -> fenetre~500).
  function applyShape(id, bootstrap) {
    if (!bootstrap && viewer.isReady()) refresh(id, true);
    else firstRender(id);
  }

  // --- chargement du module ----------------------------------------------
  const loaded = await loadModule();
  Module = loaded.Module;
  // Un module obsolete est plus actionnable que l'avis o3dv : il a le dernier mot.
  if (loaded.staleMessage) bnr.report(loaded.staleMessage);
  bnr.seal();

  // --- cablage des controles communs -------------------------------------
  modelColorInput.addEventListener("input", viewer.applyModelColor);
  bgColorInput.addEventListener("input", () => viewer.applyBackground(bgColorInput.value));
  wireframeInput.addEventListener("change", viewer.applyWireframe);
  el("resetView").addEventListener("click", viewer.resetView);

  // Verdict de la garde d'export (OBJ, GLB, STL) : banniere sur refus, maillage
  // non strict ou defaut d'impression ; sinon banniere effacee et etat de
  // l'impression dans la ligne d'etat (reportExportVerdict).
  // Une forme dont la generation echoue (shapeError) n'est pas exportee : l'export
  // regenere, puis rend ce motif en refus.
  const withVerdict = (fn) => () => {
    if (currentId < 0) return;
    const verdict = fn(Module, currentId, filenameInput.value);
    if (verdict && verdict.refused !== undefined) verdict.refused = frenchRefusal(verdict.refused);
    reportExportVerdict(bnr, verdict, setStatus);
  };
  el("downloadObjBtn").addEventListener("click", withVerdict(downloadObj));
  el("downloadGlbBtn").addEventListener("click", withVerdict(downloadGlb));
  el("downloadStlBtn").addEventListener("click", withVerdict(downloadStl));

  // Deep-link des parametres : toute cle de la query string egale a l'identifiant
  // (`id` de getParams, Parameter::Id) d'un parametre de la forme est appliquee
  // via setParam. L'identifiant vaut le libelle tant qu'aucun n'est pose (ex.
  // ?shape=Gothic%20Window&Rosette%20foil%20count=18&Offset%20outer=40). Utile pour
  // les captures automatisees.
  //
  // N'ecrit QUE les valeurs -- pas de reconstruction de panneau ni de rendu. C'est
  // setShape qui enchaine, de sorte que la forme est affichee UNE seule fois, deja
  // aux valeurs demandees : la version precedente rendait d'abord les valeurs par
  // defaut puis re-declenchait un chargement o3dv par-dessus, et le recadrage
  // camera du second chargement partait de la geometrie du premier.
  //
  // Les valeurs hors bornes sont ramenees a la borne une fois toutes ecrites : les
  // bornes d'un parametre peuvent dependre d'un autre.
  function applyQueryParams(id) {
    const qs = new URLSearchParams(location.search);
    if (![...qs.keys()].length) return;
    const ids = new Set(JSON.parse(Module.getParams(id)).map((p) => p.id));
    const written = new Set();
    for (const [k, v] of qs.entries()) {
      if (k === "shape" || !ids.has(k)) continue;
      Module.setParam(id, k, Number(v));
      written.add(k);
    }
    for (const p of JSON.parse(Module.getParams(id))) {
      const [min, max] = p.type === "enum" ? [0, p.choices.length - 1] : [p.min, p.max];
      if (!written.has(p.id) || typeof p.value !== "number" || !(min <= max)) continue;
      const value = Math.min(Math.max(p.value, min), max);
      if (value !== p.value) Module.setParam(id, p.id, value);
    }
  }

  // ------------------------------------------------------------------------
  // Contexte rendu a la page.
  // ------------------------------------------------------------------------
  const ctx = {
    Module,
    viewer,
    banner: bnr,
    setStatus,
    footerExtras: el("footerExtras"),

    currentId: () => currentId,

    // Libere la forme courante. Les pages l'appellent AVANT de creer la suivante :
    // sur un relief d'image, garder les deux en memoire le temps de la generation
    // doublerait la pointe d'occupation du tas.
    destroyCurrent() {
      if (currentId !== -1) { Module.destroyShape(currentId); currentId = -1; }
    },

    // Adopte la forme `id` : nom de fichier suggere, panneau reconstruit,
    // affichage, boutons d'export actifs.
    //
    //   bootstrap : force le rechargement complet o3dv (imports de fichier)
    //   deepLink  : applique d'abord les parametres de la query string
    setShape(id, name, { bootstrap = false, deepLink = false } = {}) {
      if (currentId !== -1 && currentId !== id) Module.destroyShape(currentId);
      currentId = id;
      filenameInput.value = name;
      if (deepLink) applyQueryParams(id);
      buildPanel(Module, paramsEl, id, scheduleUpdate, labels);
      for (const b of exportBtns) b.disabled = false;
      applyShape(id, bootstrap);
    },

    // Renvoie un declencheur `run(file)` : cf. createFileInputs (ui.js). Permet a
    // une page de rejouer son propre import sur un fichier synthetique, par
    // exemple l'image chargee par defaut au demarrage.
    registerFileInput(input, handler) { return files.register(input, handler); },

    // Enregistre `fn(id, materials)`, appele apres chaque affichage de la forme courante.
    onShapeShown(fn) { shownHooks.push(fn); },
  };

  return ctx;
}

// Enveloppe l'amorcage d'une page : toute exception part dans la zone d'attente
// du viewer au lieu de finir en unhandled rejection invisible.
export function runPage(main) {
  main().catch((e) => {
    console.error(e);
    const hint = el("viewerHint");
    if (hint) { hint.hidden = false; hint.textContent = "Erreur : " + e.message; }
  });
}
