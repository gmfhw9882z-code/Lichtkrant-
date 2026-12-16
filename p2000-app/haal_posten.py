#!/usr/bin/env python3
"""Maakt 03_Lichtkrant/Posten.h: ambulanceposten en brandweerkazernes binnen 40 km van huis uit OpenStreetMap (Overpass)."""
import json, math, urllib.request, urllib.parse, os
LAT, LON = 51.69, 5.30
q = '[out:json][timeout:60];(nwr["emergency"="ambulance_station"](51.40,4.90,51.90,5.90);nwr["amenity"="fire_station"](51.40,4.90,51.90,5.90););out center tags;'
d = json.load(urllib.request.urlopen(urllib.request.Request("https://maps.mail.ru/osm/tools/overpass/api/interpreter", urllib.parse.urlencode({"data": q}).encode()), timeout=90))
km = lambda la, lo: math.hypot((la - LAT) * 111.2, (lo - LON) * 111.2 * math.cos(math.radians(LAT)))
A, B = [], []
for e in d["elements"]:
    t = e.get("tags", {}); c = e.get("center", e); n = t.get("name", "")
    la, lo = round(c["lat"], 4), round(c["lon"], 4)
    if km(la, lo) > 40: continue
    if t.get("emergency") == "ambulance_station": A.append((la, lo))
    elif t.get("amenity") == "fire_station" and not any(w in n.lower() for w in ("bedrijf", "vliegbasis", "opleiding")) and "Taxandria" not in t.get("operator", ""): B.append((la, lo))
arr = lambda nm, L: "const PostPos %s[] = {%s};\n" % (nm, ", ".join("{%.4ff, %.4ff}" % x for x in sorted(set(L))))
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "03_Lichtkrant", "Posten.h"), "w").write(
    "// Ambulanceposten en brandweerkazernes rond huis (binnen 40 km), uit OpenStreetMap (Overpass). Niet compleet.\n"
    "// Voor de geschatte aanrijtijd op het meldingsscherm (versie 5.26). Opnieuw maken: python3 p2000-app/haal_posten.py\n"
    "#pragma once\nstruct PostPos { float lat, lon; };\n" + arr("POSTEN_AMBU", A) + arr("POSTEN_BRW", B))
print(len(A), len(B))
