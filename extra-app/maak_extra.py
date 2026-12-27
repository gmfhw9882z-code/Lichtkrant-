#!/usr/bin/env python3
"""Maakt 03_Lichtkrant/Extra.h uit index.html (ingepakt met gzip, zodat hij snel laadt).
Alleen nodig als je index.html zelf aanpast:  python3 maak_extra.py"""
import hashlib, os, sys

hier = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(hier, "..", "tools"))
from pakin import pak

html, gz = pak(os.path.join(hier, "index.html"))
etag = '"' + hashlib.sha1(html).hexdigest()[:12] + '"'
regels = []
for i in range(0, len(gz), 20):
    regels.append("  " + ",".join("0x%02x" % b for b in gz[i:i + 20]) + ",")
uit = os.path.join(hier, "..", "03_Lichtkrant", "Extra.h")
with open(uit, "w", encoding="utf-8", newline="\n") as f:
    f.write("// De pagina voor de spellen en het tekenen (/spel, /teken en /foto), ingepakt (gzip). Gemaakt door extra-app/maak_extra.py uit\n")
    f.write("// extra-app/index.html. Niet met de hand aanpassen.\n")
    f.write("#pragma once\n#include <Arduino.h>\n\n")
    f.write("#define EXTRA_ETAG %s\n" % ('"\\"' + etag.strip('"') + '\\""'))
    f.write("const size_t EXTRA_GZ_LEN = %d;  // %d bytes uitgepakt\n" % (len(gz), len(html)))
    f.write("const uint8_t EXTRA_GZ[] PROGMEM = {\n%s\n};\n" % "\n".join(regels))
print("Extra.h: %d bytes ingepakt (%d uitgepakt), ETag %s" % (len(gz), len(html), etag))
