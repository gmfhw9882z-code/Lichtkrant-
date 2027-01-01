#!/usr/bin/env python3
"""Haalt de extra bronnen van Seinpost op en schrijft ze als kleine JSON-bestanden in de doelmap.

Draait elke 5 minuten in GitHub Actions (pages.yml). Browsers mogen deze bronnen niet zelf lezen (geen CORS),
daarom staat er een kopie op dezelfde site als de app:
  nieuws.json          kop, korte samenvatting, plaats en link van regionale 112-nieuwssites
  waarschuwingen.json  weerwaarschuwingen van MeteoAlarm (KNMI)
  lifeliner.json       positie van de traumahelikopters volgens ADS-B (adsb.lol, vrijwilligersnetwerk)

Elke bron mag mislukken: dan ontbreekt alleen dat bestand en toont de app dat eerlijk.
Gebruik: haal_extra.py <doelmap>
"""
import json, re, sys, time, html, urllib.request
import xml.etree.ElementTree as ET
from email.utils import parsedate_to_datetime
from datetime import datetime, timezone

UA = "Seinpost-kopie (GitHub Actions, 1x per 5 min)"
NIEUWS = [  # naam, feed
    ("112 Utrecht", "https://112utrecht.nl/feed/"),
    ("112 Brabant", "https://112brabant.nl/feed/"),
    ("112 West-Brabant", "https://112westbrabant.nl/feed/"),
    ("112 Groningen", "https://112groningen.nl/feed/"),
    ("112 Drenthe", "https://112drenthe.nl/feed/"),
    ("112 Flevoland", "https://112flevoland.nl/feed/"),
    ("112 Overijssel", "https://112overijssel.nl/feed/"),
    ("112 Ede", "https://www.112ede.nl/feed/"),
    ("112 Rotterdam", "https://112rotterdam.nl/feed/"),
    ("112 Amsterdam", "https://112amsterdam.nl/feed/"),
]
METEOALARM = "https://feeds.meteoalarm.org/feeds/meteoalarm-legacy-atom-netherlands"
ADSB = "https://api.adsb.lol/v2/point/52.1/5.3/250"


def haal(url, timeout=25):
    r = urllib.request.Request(url, headers={"User-Agent": UA, "Accept": "*/*"})
    with urllib.request.urlopen(r, timeout=timeout) as f:
        return f.read()


def schoon(s, n=240):
    s = re.sub(r"<[^>]+>", " ", html.unescape(s or ""))
    s = re.sub(r"\s+", " ", s).strip()
    return s if len(s) <= n else s[: n - 1].rsplit(" ", 1)[0] + "…"


def plaats_uit(tekst):
    m = re.match(r"^\s*(['’]?[A-ZÀ-Ý][A-ZÀ-Ý'’ .\-]{2,40}?)\s+[–—-]\s+", tekst)
    if not m:
        return ""
    p = re.sub(r"(?<!^)\b(Aan|Den|Op|De|Het|En|Bij|Ter|Van)\b", lambda w: w.group().lower(), m.group(1).title())
    return re.sub(r"^['’]S(?=[ \-])", "'s", p).replace("Ij", "IJ")  # Bergen op Zoom, Capelle aan den IJssel


def nieuws():
    items = []
    grens = time.time() - 4 * 86400
    for naam, url in NIEUWS:
        try:
            root = ET.fromstring(haal(url))
        except Exception as e:  # een site die even uit de lucht is mag de rest niet breken
            print("nieuws mislukt:", naam, e)
            continue
        for it in root.iter("item"):
            t = (it.findtext("title") or "").strip()
            link = (it.findtext("link") or "").strip()
            try:
                d = parsedate_to_datetime(it.findtext("pubDate"))
            except Exception:
                continue
            if not t or not link.startswith("https://") or d.timestamp() < grens:
                continue
            tekst = html.unescape(it.findtext("description") or "")
            items.append({"t": t, "u": link, "b": naam, "w": int(d.timestamp()), "s": schoon(tekst), "p": plaats_uit(schoon(tekst, 400))})
    items.sort(key=lambda x: -x["w"])
    return {"t": int(time.time()), "items": items[:150]}


def waarschuwingen():
    ns = {"a": "http://www.w3.org/2005/Atom", "cap": "urn:oasis:names:tc:emergency:cap:1.2"}
    root = ET.fromstring(haal(METEOALARM))
    items = []
    for e in root.findall("a:entry", ns):
        g = lambda tag: (e.findtext(tag, namespaces=ns) or "").strip()
        link = ""
        for l in e.findall("a:link", ns):
            if l.get("rel") in (None, "alternate"):
                link = l.get("href") or link
        items.append({"t": schoon(g("a:title"), 120), "e": g("cap:event"), "ernst": g("cap:severity"), "g": g("cap:areaDesc"),
                      "v": g("cap:onset") or g("cap:effective"), "tot": g("cap:expires"), "s": schoon(g("a:summary") or g("a:content"), 300), "u": link})
    return {"t": int(time.time()), "items": items}


def lifeliner():
    d = json.loads(haal(ADSB))
    items = []
    for a in d.get("ac", []):
        call = (a.get("flight") or "").strip()
        if not call.upper().startswith("LIFELN"):
            continue
        if "lat" not in a or "lon" not in a:
            continue
        items.append({"c": call, "lat": a["lat"], "lon": a["lon"], "h": a.get("alt_baro") if isinstance(a.get("alt_baro"), (int, float)) else 0,
                      "v": a.get("gs"), "k": a.get("track"), "ty": a.get("t"), "r": a.get("r"), "z": a.get("seen", 0)})
    return {"t": int(time.time()), "items": items}


def main(doel):
    for naam, f in (("nieuws.json", nieuws), ("waarschuwingen.json", waarschuwingen), ("lifeliner.json", lifeliner)):
        try:
            data = f()
        except Exception as e:
            print("mislukt:", naam, e)
            continue
        with open(f"{doel}/{naam}", "w", encoding="utf-8") as fh:
            json.dump(data, fh, ensure_ascii=False, separators=(",", ":"))
        print(naam, len(data["items"]), "items")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
