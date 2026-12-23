#!/usr/bin/env python3
"""Maakt van de echte firmware een proefversie voor de simulator: alleen de wifi wordt vervangen (NepNet.h)."""
import os, shutil, sys, re
bron, doel = sys.argv[1], sys.argv[2]
naam = os.path.basename(doel.rstrip('/'))
shutil.copytree(bron, doel, dirs_exist_ok=True)
s = open(f'{doel}/03_Lichtkrant.ino').read(); os.remove(f'{doel}/03_Lichtkrant.ino')
shutil.copy(os.path.join(os.path.dirname(__file__), 'NepNet.h'), doel)
def ruil(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a)
    s = s.replace(a, b)
ruil('#include "Bouw.h"', '#include "NepNet.h"\n#include "Bouw.h"')
ruil('  laadPlanning();\n  laadTellingen();', '  if (!wifiSsid.length()) { wifiSsid = "PROEF"; wifiPw = "proefproef"; }\n  laadPlanning();\n  laadTellingen();')
ruil('  server.begin();\n', '''  server.on("/proef", HTTP_GET, []() {  // ?verlies=N (procent), ?hap=N (kB geheugen bezet houden zoals de wifi dat doet)
    if (server.hasArg("verlies")) nepVerlies = server.arg("verlies").toInt();
    for (int i = server.arg("hap").toInt(); i > 0; i--) malloc(1000);
    char b[200];
    snprintf(b, sizeof(b), "rx %u tx %u weg %u heap %u min %u blok %u up %u goed %d\\n", (unsigned)nepRx, (unsigned)nepTx, (unsigned)nepWeg, (unsigned)ESP.getFreeHeap(),
             (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getMaxAllocHeap(), (unsigned)(millis() / 1000), heap_caps_check_integrity_all(true));
    server.send(200, "text/plain", b);
  });
  server.begin();
''')
open(f'{doel}/{naam}.ino', 'w').write(s)
