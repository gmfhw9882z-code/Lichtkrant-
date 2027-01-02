// P2000-loader: klein startscript voor Scriptable. Haalt (hooguit elke 6 uur) de nieuwste P2000-widget-code
// uit de GitHub-repo van Yent op en voert die uit; zonder internet gebruikt hij de laatst opgeslagen kopie.
// Zet dit script op je widget (naam bijv. "P2000"). Alleen veilig zolang de repo van jou is.
const URL_CODE = "https://raw.githubusercontent.com/gmfhw9882z-code/Lichtkrant-/main/iphone-widget/P2000-widget.js";
async function laad() {
  const fm = FileManager.local();
  const pad = fm.joinPath(fm.documentsDirectory(), "P2000-code.js");
  const verouderd = !fm.fileExists(pad) || Date.now() - fm.modificationDate(pad).getTime() > 6 * 3600 * 1000;
  if (verouderd) {
    try {
      const rq = new Request(URL_CODE); rq.timeoutInterval = 15;
      const code = await rq.loadString();
      if (code.includes("INSTELLING") && code.includes("startVeilig") && code.length > 5000) fm.writeString(pad, code);
    } catch (e) { /* offline: oude kopie gebruiken */ }
  }
  if (!fm.fileExists(pad)) throw new Error("Geen internet en nog geen opgeslagen kopie van de widgetcode.");
  const wcfg = typeof WCFG_TOPIC !== "undefined" ? String(WCFG_TOPIC || "") : "";  // door Seinpost vooraan geplakt
  const start = new Function("P2000_LOADER", "WCFG_TOPIC", fm.readString(pad) + "\nreturn startVeilig;")(true, wcfg);
  await start();
}
try {
  await laad();
} catch (e) {  // laat zien wat er misgaat in plaats van een lege widget
  const w = new ListWidget(); w.backgroundColor = new Color("#000000");
  const t = w.addText("P2000 loader fout: " + e + (e && e.line ? " (regel " + e.line + ")" : "")); t.textColor = new Color("#ff3030"); t.font = Font.systemFont(10);
  if (config.runsInWidget) Script.setWidget(w); else await w.presentMedium();
  Script.complete();
}
