// ===========================================================================
//  Legende des matieres affichees, dans <section class="group legend"
//  id="legend" hidden> de la page.
// ===========================================================================

// `labels` : nom du materiau -> libelle et emploi ; un nom absent s'affiche tel
// quel. `materials` : table rendue a onShapeShown (createShell). Masquee pour un
// modele uni.
export function showLegend(labels, materials) {
  const legend = document.getElementById("legend");
  const colored = materials.filter((m) => m.kind === "color" || m.kind === "image");
  legend.replaceChildren(...colored.map((m) => {
    const row = document.createElement("div");
    row.className = "legend-row";
    const chip = document.createElement("span");
    chip.className = "legend-chip";
    chip.style.background = `rgb(${[m.r, m.g, m.b].map((c) => Math.round(c * 255)).join(" ")})`;
    row.append(chip, labels[m.name] || m.name || "");
    return row;
  }));
  legend.hidden = colored.length === 0;
}
