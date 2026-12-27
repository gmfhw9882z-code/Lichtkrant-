"""Pakt een webpagina in voor in de lichtkrant: zonder voorbeeldmodus, opmerkingen en inspringing, het
JavaScript door terser en daarna gzip met zopfli. Dat scheelt ongeveer 1/6 aan geheugen en laadtijd.
Zelfde invoer geeft altijd dezelfde uitvoer (GitHub controleert dat).
Eenmalig nodig:  (cd tools && npm ci)  en  pip install zopfli==0.4.3"""
import os, re, shutil, subprocess

try:
    from zopfli.gzip import compress
except ImportError:
    raise SystemExit("Installeer eerst zopfli:  pip install zopfli==0.4.3")

TOOLS = os.path.dirname(os.path.abspath(__file__))
TERSER = os.path.join(TOOLS, "node_modules", "terser", "bin", "terser")


def _regels(s):
    return "\n".join(r.strip() for r in s.split("\n") if r.strip())


def _js(s):
    if not os.path.exists(TERSER) or not shutil.which("node"):
        raise SystemExit("Installeer eerst terser:  cd tools && npm ci")
    opdracht = ["node", TERSER, "--compress", "passes=2", "--mangle", "--toplevel", "--ecma", "2020"]
    return subprocess.run(opdracht, input=s.encode(), capture_output=True, check=True).stdout.decode().strip()


def pak(bron):
    """Geeft (kleine html, gzip) van het bestand op pad bron."""
    with open(bron, encoding="utf-8") as f:
        html = f.read()
    html = re.sub(r"/\*DEMO\*/[\s\S]*?/\*EINDE DEMO\*/", "", html)  # voorbeeld zonder lichtkrant
    uit = []
    for deel in re.split(r"(<script>[\s\S]*?</script>|<style>[\s\S]*?</style>)", html):
        if deel.startswith("<script>"):
            deel = "<script>" + _js(deel[8:-9]) + "</script>"
        elif deel.startswith("<style>"):
            deel = _regels(re.sub(r"/\*[\s\S]*?\*/", "", deel))
        else:
            deel = _regels(re.sub(r"<!--[\s\S]*?-->", "", deel))
        if deel:
            uit.append(deel)
    klein = "\n".join(uit).encode()
    return klein, compress(klein, numiterations=15)
