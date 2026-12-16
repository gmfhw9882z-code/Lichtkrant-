#!/usr/bin/env python3
"""Haalt de echte cijfers over uitruk- en aanrijtijden op en zet ze in p2000-app/index.html (tussen REGIOCIJFERS-markeringen).
Bronnen (open data, stopgezet, dus één keer ophalen is genoeg):
 - brandweer per veiligheidsregio 2019: CBS 83123NED (starttijd, alarmering, uitruktijd, rijtijd, responstijd)
 - ambulance per RAV-regio 2016: RIVM 50001NED (A1 en A2: meldtijd, uitruktijd, aanrijtijd, responstijd)
Draai daarna python3 p2000-app/maak_seinpost.py."""
import json, re, os, urllib.request
def get(u):
    return json.load(urllib.request.urlopen(u, timeout=60))
brw = {x["RegioS"].strip(): x for x in get("https://opendata.cbs.nl/ODataApi/odata/83123NED/TypedDataSet?$filter=Perioden%20eq%20%272019JJ00%27")["value"]}
amb = {x["RegioS"].strip(): x for x in get("https://dataderden.cbs.nl/ODataApi/OData/50001NED/TypedDataSet?$filter=Perioden%20eq%20%272016JJ00%27")["value"]}
namen = {x["Key"].strip(): x["Title"].replace(" (VR)", "") for x in get("https://opendata.cbs.nl/ODataApi/odata/83123NED/RegioS")["value"]}
VR_PO = {"VR01":"PO01","VR02":"PO02","VR03":"PO03","VR04":"PO04","VR05":"PO05","VR06":"PO06","VR07":"PO07","VR08":"PO08","VR09":"PO09","VR10":"PO10","VR11":"PO50","VR12":"PO12","VR13":"PO50","VR14":"PO14","VR15":"PO15","VR16":"PO16","VR17":"PO17","VR18":"PO18","VR19":"PO19","VR20":"PO20","VR21":"PO21","VR22":"PO22","VR23":"PO23","VR24":"PO24","VR25":"PO25"}
def b(x): return [x["GemiddeldeUitruktijd_3"], x["GemiddeldeRijtijd_4"], x["GemiddeldeResponstijd_5"]]
def a(x): return {"a1": [x["Meldtijd_10"], x["Uitruktijd_11"], x["Aanrijtijd_12"], x["Responstijd_9"], x["A1InzettenBinnen15Minuten_17"]],
                  "a2": [x["Meldtijd_14"], x["Uitruktijd_15"], x["Aanrijtijd_16"], x["Responstijd_13"], x["A2InzettenBinnen30Minuten_18"]]}
uit = {"NL": {"n": "Nederland", "b": b(brw["NL01"]), **a(amb["NL00"])}}
for vr, po in VR_PO.items():
    uit[vr] = {"n": namen[vr], "b": b(brw[vr]), **a(amb[po])}
js = "const REGIOCIJFERS = " + json.dumps(uit, ensure_ascii=False, separators=(",", ":")) + ";"
p = os.path.join(os.path.dirname(os.path.abspath(__file__)), "index.html")
h = open(p, encoding="utf-8").read()
h2, n = re.subn(r"(/\* REGIOCIJFERS-begin \*/\n).*?(\n/\* REGIOCIJFERS-eind \*/)", lambda m: m.group(1) + js + m.group(2), h, flags=re.S)
assert n == 1, "markeringen niet gevonden"
open(p, "w", encoding="utf-8").write(h2)
print("ok", len(js), "tekens")
