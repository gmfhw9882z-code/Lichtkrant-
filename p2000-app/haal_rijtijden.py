#!/usr/bin/env python3
"""Maakt 03_Lichtkrant/Rijtijden.h: voor elke plaats in PLAATSEN (03_Lichtkrant.ino) de snelste rijtijd (seconden,
gewoon verkeer, OSRM/OpenStreetMap) van de dichtstbijzijnde post naar het midden van de plaats, apart voor ambulance en brandweer.
De ESP32 heeft geen routedienst; deze tabel is de route-uitkomst, vooraf uitgerekend. Print ook een ijktabel naast de regio-gemiddelden.
Gebruik: python3 p2000-app/haal_rijtijden.py   (internet nodig; Posten.h komt uit haal_posten.py)"""
import json, math, os, re, time, urllib.request
MAP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "03_Lichtkrant")
ino = open(os.path.join(MAP, "03_Lichtkrant.ino"), encoding="utf-8").read()
blok = ino[ino.index("const PlaatsPos PLAATSEN[] = {"):]
blok = blok[:blok.index("};")]
plaatsen = [(n, float(a), float(b)) for n, a, b in re.findall(r'\{"([^"]+)",\s*([\d.]+)f,\s*([\d.]+)f\}', blok)]
posten = open(os.path.join(MAP, "Posten.h"), encoding="utf-8").read()
def lees(naam):
    m = re.search(naam + r"\[\] = \{(.*?)\};", posten, re.S)
    return [(float(a), float(b)) for a, b in re.findall(r"\{([\d.]+)f, ([\d.]+)f\}", m.group(1))]
LIJST = {"AMBU": lees("POSTEN_AMBU"), "BRW": lees("POSTEN_BRW")}
km = lambda a, b: math.hypot((a[0] - b[0]) * 111.2, (a[1] - b[1]) * 111.2 * math.cos(math.radians(a[0])))
def osrm_min(p, bronnen):
    """Snelste rijtijd (s) van de 6 dichtstbij gelegen posten naar p."""
    kand = sorted(bronnen, key=lambda q: km(q, p))[:6]
    co = ";".join("%.5f,%.5f" % (q[1], q[0]) for q in kand + [p])
    url = "https://router.project-osrm.org/table/v1/driving/%s?sources=%s&destinations=%d&annotations=duration" % (co, ";".join(map(str, range(len(kand)))), len(kand))
    for poging in range(4):
        try:
            d = json.load(urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "lichtkrant-ijking/1.0"}), timeout=30))
            t = [r[0] if r[0] is not None else 1e9 for r in d["durations"]]
            i = t.index(min(t))
            return (round(t[i]), bronnen.index(kand[i])) if t[i] < 1e9 else (0, 0)
        except Exception as e:
            time.sleep(3 * (poging + 1))
    return (0, 0)  # 0 = onbekend
res = {}
for soort, bronnen in LIJST.items():
    res[soort] = []
    for n, la, lo in plaatsen:
        res[soort].append(osrm_min((la, lo), bronnen) if min(km(q, (la, lo)) for q in bronnen) <= 8 else (0, 0))  # posten staan alleen binnen 40 km van huis: ver daarbuiten is de dichtstbijzijnde bekende post niet de echte
        time.sleep(0.4)  # vriendelijk voor de gratis dienst
def rij(L): return ", ".join(str(x) for x in L)
sec = {k: [x[0] for x in v] for k, v in res.items()}
idx = {k: [x[1] for x in v] for k, v in res.items()}
open(os.path.join(MAP, "Rijtijden.h"), "w").write(
    "// Rijtijd (seconden, gewoon verkeer, OSRM) van de snelste van de 6 dichtstbijzijnde posten naar het midden van elke plaats in PLAATSEN.\n"
    "// Zelfde volgorde als PLAATSEN; 0 = onbekend. Opnieuw maken: python3 p2000-app/haal_rijtijden.py (versie 5.31)\n#pragma once\n"
    "const uint16_t RIJTIJD_AMBU[] = {%s};\nconst uint16_t RIJTIJD_BRW[] = {%s};\n"
    "// welke post (index in POSTEN_AMBU / POSTEN_BRW) het snelst was\n"
    "const uint8_t RIJPOST_AMBU[] = {%s};\nconst uint8_t RIJPOST_BRW[] = {%s};\n" % (rij(sec["AMBU"]), rij(sec["BRW"]), rij(idx["AMBU"]), rij(idx["BRW"])))
# ijktabel: model = uitruk + rijtijd x 0,75 (spoed) tegen het regio-gemiddelde Brabant-Noord (ambu A1 8,3; brw 9,4 min)
print("%-14s %5s %5s | model ambu / brw (min)" % ("plaats", "ambs", "brws"))
sa = sb = na = nb = 0
for i, (n, la, lo) in enumerate(plaatsen):
    a, b = sec["AMBU"][i], sec["BRW"][i]
    print("%-14s %5d %5d | %4.1f %4.1f" % (n, a, b, 1 + a * .75 / 60, 5 + b * .75 / 60))
    if 0 < a and km(plaatsen[0][1:], (la, lo)) < 15: sa += 1 + a * .75 / 60; na += 1
    if 0 < b and km(plaatsen[0][1:], (la, lo)) < 15: sb += 5 + b * .75 / 60; nb += 1
print("gemiddelde model binnen 15 km van huis: ambu %.1f (echt regio 8,3), brw %.1f (echt regio 9,4)" % (sa / max(na, 1), sb / max(nb, 1)))
