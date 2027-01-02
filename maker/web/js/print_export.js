// ===========================================================================
//  Groupe « Export pour impression 3D » des edifices : eglises romanes et
//  gothiques.
// ===========================================================================
//  Le module derive la forme une seconde fois, tuiles et pierres en geometrie (binding
//  exportPrint) : le maillage affiche n'est pas touche. Le calcul bloque la page ;
//  « Calcul en cours » est donc peint avant l'appel.
// ===========================================================================

import { exportFailed, exportVerdict, safeName, saveBlob } from "./exporters.js";

const TYPES = { stl: "model/stl", glb: "model/gltf-binary", "3mf": "model/3mf" };

// Bornes de PrintReliefOptions (romanesque_print_relief.h).
// `whole` : un point ou une virgule devant trois chiffres y serait pris pour un separateur de milliers.
const SCALE  = { label: "Échelle", min: 1, max: 1000, unit: "", example: "100 pour le 1/100", whole: true };
const DETAIL = { label: "Détail minimal", min: 0.01, max: 2, unit: " mm", example: "0,2" };

const french = (x, digits = 0) =>
  x.toLocaleString("fr-FR", { minimumFractionDigits: digits, maximumFractionDigits: digits });

// Nombre saisi, virgule ou point decimal, milliers separes par des espaces : { value } ou { error }.
export function readNumber(text, { label, min, max, unit, example, whole }) {
  const t = text.trim();
  if (t === "") return { error: `${label} : valeur manquante, par exemple ${example}` };
  const n = /^[+-]?\d{1,3}(\s\d{3})+([.,]\d*)?$/.test(t) ? t.replace(/\s/g, "") : t;
  if (!/^[+-]?(\d+([.,]\d*)?|[.,]\d+)$/.test(n))
    return { error: `${label} : « ${t} » n'est pas un nombre, par exemple ${example}` };
  if (whole && /^[+-]?[1-9]\d{0,2}[.,]\d{3}$/.test(n)) {
    const [units, rest] = n.split(/[.,]/);
    return { error: `${label} : « ${t} » est ambigu, écrire ${units}${rest} ou ${Number(`${units}.${rest}`).toLocaleString("fr-FR")}` };
  }
  const value = Number(n.replace(",", "."));
  if (value < min || value > max)
    return { error: `${label} : ${t}${unit} est hors limites, de ${min.toLocaleString("fr-FR")} à ${max.toLocaleString("fr-FR")}${unit}` };
  return { value };
}

// Motifs de la bibliotheque (romanesque_print.cpp, romanesque_tile_relief.cpp, romanesque_stone_relief.cpp), ecrits sans accents
// ni virgule decimale pour la console. Ceux des grammaires, qui citent le fichier et la ligne, restent tels quels.
const ACCENTS = {
  Echelle: "Échelle", detail: "détail", reduire: "réduire", memoire: "mémoire", ecriture: "écriture", ecrire: "écrire",
  matiere: "matière", acces: "accès", decompresse: "décompressé",
};
export function accented(motif) {
  if (motif.startsWith("réglages refusés")) return motif;
  return motif.replace("detail minimal a ", "detail minimal à ").replace(/\b[A-Za-z]+\b/g, (w) => (Object.hasOwn(ACCENTS, w) ? ACCENTS[w] : w)).replace(/(\d)\.(\d+) mm/g, "$1,$2 mm");
}

// Valeur de `relief` du binding exportPrint.
export const reliefKind = (tiles, stones) => (tiles ? (stones ? "tout" : "tuiles") : stones ? "pierres" : "aucun");

// Le module rend le relief qu'il a applique. Un autre, ou aucun, ou un format de la page qu'il ne connait pas : il n'est
// pas du meme age qu'elle, et son fichier, ou son motif, ne repond pas a la demande. Rend le motif, ou null.
export function staleModule(res, asked) {
  if (res.relief === asked && !(res.refused ?? "").startsWith("format inconnu")) return null;
  return "le module WebAssembly n'est pas de la même version que cette page. " +
         "Rechargez avec Ctrl+Shift+R, ou relancez cgwasm\\build.ps1.";
}

// Cote imprimee : 0,2 s'ecrit 0,20 et 0,155 garde son millieme.
const size = (x) => x.toLocaleString("fr-FR", { minimumFractionDigits: 2, maximumFractionDigits: 3 });

// Compte rendu des pierres posees ; vide sans elles. Les joints de la pierre taillee n'y sont pas.
export function describeStones(stones) {
  if (!stones) return "";
  const text = `${french(stones.count)} pierres, saillie de ${size(stones.reliefMm)} mm, joints des ${stones.dressed ? "pierres taillées" : "moellons"} de ${size(stones.jointMm)} mm` +
               (stones.jointWidened ? ", élargis au détail minimal" : "");
  return stones.reliefBounded ? `${text}. Attention : saillie plus fine que le détail minimal, les pierres risquent de ne pas s'imprimer` : text;
}

// Compte rendu des matieres d'un 3MF ; vide pour un autre format.
export function describeMatters(matters) {
  if (!matters) return "";
  if (matters.length === 1 && matters[0].name === "") return "sans matières (Materials à No) : un seul objet, gris";
  const list = matters.map((m) => `${m.label} ${french(m.triangles)}`).join(", ");
  const painted = matters.filter((m) => m.pieces === 0).map((m) => m.label);
  return `triangles par matière : ${list}` + (painted.length ? ` (sans objet propre : ${painted.join(", ")})` : "");
}

// Rend la main au navigateur le temps d'une image. Un onglet masque ne peint pas : le delai suffit.
const painted = () => new Promise((done) => {
  requestAnimationFrame(() => setTimeout(done));
  setTimeout(done, 300);
});

const ROMAN_HELP = `
    <p class="hint-sm">Tuiles et pierres des murs deviennent de la géométrie, dans le fichier seulement. STL : pièce en
      millimètres, à l'échelle choisie. GLB : édifice en vraie grandeur, en mètres ; l'échelle n'y règle que la
      finesse du relief. 3MF : comme le STL, en couleurs unies ; chaque élément est rangé dans l'objet de sa matière principale, et l'enduit, seulement peint sur les murs, n'a pas d'objet à lui. Détail minimal : le plus petit relief que l'imprimante rend.</p>
    <p class="hint-sm">Aux petites échelles, vitrages et ferrures sont trop fins pour être imprimés :
      <code>Glazing</code> à <code>No</code> et <code>Door leaves</code> à <code>None</code> les retirent.
      Le modèle est fait de volumes qui se pénètrent : le logiciel d'impression doit les réunir.</p>`;

// Monte le groupe sous les exports ordinaires. Ne monte rien si le module ne porte pas le binding.
//
//   reliefs       : faux pour une forme sans relief de tuiles ni de pierres ; ni cases, ni detail minimal
//   stones        : faux pour une forme dont les murs refusent le relief des pierres ; pas de case
//   help          : texte sous les boutons
//   frenchNote    : ecart annonce par l'export (`notes`) -> phrase affichee
//   frenchRefusal : motif de refus d'une grammaire -> phrase affichee
export function mountPrintExport(ctx, { reliefs = true, stones: dressing = true, help = ROMAN_HELP, frenchNote = (note) => note, frenchRefusal = (motif) => motif } = {}) {
  if (typeof ctx.Module.exportPrint !== "function") return;

  const group = document.createElement("section");
  group.className = "group";
  group.id = "printExport";
  group.innerHTML = `
    <div class="lbl">Export pour impression 3D</div>
    <div class="ctrlrow"><label for="printRelief">Relief des tuiles</label><input type="checkbox" id="printRelief" checked></div>
    <div class="ctrlrow"><label for="printStones">Relief des pierres</label><input type="checkbox" id="printStones" checked></div>
    <div class="ctrlrow"><label for="printScale">Échelle 1/</label><input type="text" inputmode="decimal" class="num" id="printScale" value="100" autocomplete="off"></div>
    <div class="ctrlrow"><label for="printDetail">Détail minimal (mm)</label><input type="text" inputmode="decimal" class="num" id="printDetail" value="0,2" autocomplete="off"></div>
    <div class="btnrow">
      <button id="printStlBtn">STL</button>
      <button id="printGlbBtn">GLB</button>
      <button id="print3mfBtn">3MF</button>
    </div>
    <div id="printResult" class="stats" role="status"></div>
    <div id="printNotes" class="stats" role="status"></div>${help}`;
  ctx.footerExtras.append(group);

  const field = (id) => group.querySelector(id);
  const tiles = field("#printRelief"), stones = field("#printStones"), scale = field("#printScale"), detail = field("#printDetail");
  const buttons = { stl: field("#printStlBtn"), glb: field("#printGlbBtn"), "3mf": field("#print3mfBtn") };
  const result = field("#printResult"), notes = field("#printNotes");
  if (!reliefs) {
    for (const box of [tiles, stones]) box.checked = false;
    for (const input of [tiles, stones, detail]) input.closest(".ctrlrow").remove();
  }

  if (reliefs && !dressing) {
    stones.checked = false;
    stones.closest(".ctrlrow").remove();
  }

  const show = (text, isError = false, changes = []) => {
    notes.replaceChildren(...changes.map((note) => Object.assign(document.createElement("div"), { textContent: `• ${frenchNote(note)}` })));
    result.className = isError ? "banner" : "stats";
    result.textContent = text;
    if (text) result.scrollIntoView({ block: "nearest" });
  };
  const setBusy = (busy) => { for (const b of Object.values(buttons)) b.disabled = busy; };

  // Case dont parle le motif affiche, s'il vient du module ; ou le message porte sur une saisie.
  let aboutRelief = null, aboutFields = false;

  // Sans relief a cocher, un refus ne vient que des reglages de la forme : il tombe quand elle est regeneree.
  if (!reliefs) ctx.onShapeShown(() => { if (result.className === "banner" && !aboutFields) show(""); });

  // Etat des champs, marque sur ceux qui sont fautifs : { values } ou { errors }.
  function readFields() {
    const values = { relief: reliefKind(tiles.checked, stones.checked) };
    const errors = [];
    for (const [key, input, rule] of [["scale", scale, SCALE], ["detail", detail, DETAIL]]) {
      const used = key === "scale" || tiles.checked || stones.checked;
      const { value, error } = used ? readNumber(input.value, rule) : { value: 0.2 };
      values[key] = value;
      input.setAttribute("aria-invalid", String(!!error));
      if (error) { errors.push(error); input.setAttribute("aria-describedby", result.id); }
      else input.removeAttribute("aria-describedby");
    }
    return errors.length ? { errors } : { values };
  }

  for (const box of [tiles, stones]) box.addEventListener("change", () => {
    detail.disabled = !tiles.checked && !stones.checked;
    if (aboutFields) {
      const { errors } = readFields();
      aboutFields = !!errors;
      show(errors ? errors.join(" ; ") : "", !!errors);
    } else if (aboutRelief === box) {
      aboutRelief = null;
      show("");
    }
  });

  function exportNow(format, { relief, scale: n, detail: mm }) {
    // Les pierres se lisent dans le nom.
    const suffix = relief === "pierres" || relief === "tout" ? `-${relief}` : "";
    const base = `${safeName(document.getElementById("filename").value, "")}-impression-1-${String(n).replace(".", "_")}${suffix}`;
    let res;
    try {
      res = ctx.Module.exportPrint(ctx.currentId(), base, format, relief, n, mm);
      const stale = staleModule(res, relief);
      if (stale) res = { refused: stale };
    } catch (e) {
      res = exportFailed(e);
    }
    const verdict = exportVerdict(res);
    if (verdict && verdict.refused !== undefined) {
      aboutRelief = verdict.refused.startsWith("Relief des tuiles") ? tiles : verdict.refused.startsWith("Relief des pierres") ? stones : null;
      show(`Export refusé — ${frenchRefusal(accented(verdict.refused))}`, true);
      return;
    }
    const name = safeName(base, `.${format}`);
    saveBlob(new Blob([res.bytes], { type: TYPES[format] }), name);
    show(`${name} : ${french(res.triangles)} triangles · ${french(res.bytes.length / 1e6, 1)} Mo · ` +
         `imprimé au 1/${n.toLocaleString("fr-FR")} : ${res.extentMm.map((x) => french(x, 1)).join(" × ")} mm` +
         (res.stones ? ` · ${describeStones(res.stones)}` : "") +
         (res.matters ? ` · ${describeMatters(res.matters)}` : ""), false, res.notes);
  }

  for (const [format, button] of Object.entries(buttons))
    button.addEventListener("click", async () => {
      const { values, errors } = readFields();
      aboutRelief = null;
      aboutFields = !!errors;
      if (errors) { show(errors.join(" ; "), true); return; }
      // Un bouton desactive perd le focus : il lui est rendu, sauf si l'utilisateur est alle ailleurs.
      const focused = document.activeElement === button;
      setBusy(true);
      show("Calcul en cours…");
      await painted();
      try {
        exportNow(format, values);
      } finally {
        // Les clics donnes pendant le calcul sont livres avant, sur des boutons encore inactifs.
        setTimeout(() => {
          setBusy(false);
          if (focused && (document.activeElement === document.body || document.activeElement === null))
            button.focus({ preventScroll: true });
        });
      }
    });
}
