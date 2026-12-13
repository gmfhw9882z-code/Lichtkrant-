// P2000-loader: klein startscript voor Scriptable. Haalt (hooguit elke 6 uur) de nieuwste P2000-widget-code
// uit de GitHub-repo van Yent op en voert die uit; zonder internet gebruikt hij de laatst opgeslagen kopie.
// Zet dit script op je widget (naam bijv. "P2000"). Alleen veilig zolang de repo van jou is.
const URL_CODE = "https://raw.githubusercontent.com/gmfhw9882z-code/Lichtkrant-/main/iphone-widget/P2000-widget.js";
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
const start = new Function("P2000_LOADER", fm.readString(pad) + "\nreturn startVeilig;")(true);
await start();
