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
ruil('void herstartMet(const char *reden) {\n', 'void herstartMet(const char *reden) {\n  ets_printf("\\nHERSTART %s ram %u min %u tcp %s\\n", reden, (unsigned)ramVrij(), (unsigned)ramMin(), nepTcp());\n')
ruil('  server.begin();\n', '''  server.on("/proef", HTTP_GET, []() {  // ?verlies=N (procent), ?vrij=N (kB bruikbaar geheugen overlaten; echte wifi eet ook geheugen)
    if (server.hasArg("verlies")) nepVerlies = server.arg("verlies").toInt();
    if (server.hasArg("doof")) nepDoof = server.arg("doof").toInt();
    static void *hap[400]; static int nHap = 0;
    if (server.hasArg("vrij")) {  // zoveel kB bruikbaar geheugen overlaten, de rest bezet houden
      size_t doel = server.arg("vrij").toInt() * 1000;
      while (nHap && heap_caps_get_free_size(MALLOC_CAP_8BIT) + 1000 < doel) free(hap[--nHap]);
      while (nHap < 400 && heap_caps_get_free_size(MALLOC_CAP_8BIT) > doel + 1000 && (hap[nHap] = malloc(1000))) nHap++;
    }
    char b[400];
    snprintf(b, sizeof(b), "rx %u tx %u weg %u heap %u min %u blok %u | bruikbaar %u min %u blok %u | up %u goed %d\\n", (unsigned)nepRx, (unsigned)nepTx, (unsigned)nepWeg, (unsigned)ESP.getFreeHeap(),
             (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getMaxAllocHeap(), (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), (unsigned)(millis() / 1000), heap_caps_check_integrity_all(true));
    strlcat(b, nepTcp(), sizeof(b));
    server.send(200, "text/plain", b);
  });
  server.begin();
''')

if 'snel' in sys.argv:  # speurversie: vaker ophalen, en Speur.cpp erbij
    shutil.copy(os.path.join(os.path.dirname(__file__), 'Speur.cpp'), doel)
    ruil('  volgende = millis() + 60000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber', '  volgende = millis() + 3000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber')
    ruil('    static void *hap[400];', '    if (server.hasArg("faal")) speurFaal = server.arg("faal").toInt();\n    static void *hap[400];')
    ruil('#include "NepNet.h"', '#include "NepNet.h"\nextern volatile int speurFaal;')
    s = re.sub(r'(OPHAAL_MS\s*=\s*)[^;]+;', r'\g<1>4000;', s, count=1)
if 'vaak' in sys.argv:  # zelfde programma, alleen veel vaker beveiligd verbinden (elke 3 s) en de feed elke 4 s
    ruil('  volgende = millis() + 60000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber', '  volgende = millis() + 3000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber')
    s = re.sub(r'(OPHAAL_MS\s*=\s*)[^;]+;', r'\g<1>4000;', s, count=1)
    ruil('aanwezigVolgende = millis() + 60000;', 'aanwezigVolgende = millis() + 3000;')
    ruil('(wOk ? 15UL * 60 * 1000 : 30UL * 1000)', '3000UL')  # weer elke paar seconden in plaats van elk kwartier
open(f'{doel}/{naam}.ino', 'w').write(s)
