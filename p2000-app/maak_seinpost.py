#!/usr/bin/env python3
"""Maakt 03_Lichtkrant/Seinpost.h uit p2000-app/index.html (gzip), zodat de lichtkrant Seinpost zelf op
http://lichtkrant.local/seinpost kan tonen. Draai dit na elke wijziging van index.html:  python3 p2000-app/maak_seinpost.py"""
import hashlib, os, sys

hier = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(hier, "..", "tools"))
from pakin import pak

html, gz = pak(os.path.join(hier, "index.html"))
etag = hashlib.sha1(html).hexdigest()[:12]
regels = ["  " + ",".join("0x%02x" % b for b in gz[i:i + 20]) + "," for i in range(0, len(gz), 20)]
uit = os.path.join(hier, "..", "03_Lichtkrant", "Seinpost.h")
with open(uit, "w", encoding="utf-8", newline="\n") as f:
    f.write("// Seinpost (webapp), ingepakt (gzip). Gemaakt door p2000-app/maak_seinpost.py uit\n")
    f.write("// p2000-app/index.html. Niet met de hand aanpassen.\n")
    f.write("#pragma once\n#include <Arduino.h>\n\n")
    f.write('#define SEINPOST_ETAG "\\"%s\\""\n' % etag)
    f.write("const size_t SEINPOST_GZ_LEN = %d;  // %d bytes uitgepakt\n" % (len(gz), len(html)))
    f.write("const uint8_t SEINPOST_GZ[] PROGMEM = {\n%s\n};\n" % "\n".join(regels))
print("Seinpost.h: %d bytes ingepakt (%d uitgepakt), ETag %s" % (len(gz), len(html), etag))
