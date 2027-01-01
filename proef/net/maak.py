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
ruil('  bewaarReden(reden);\n  delay(100);\n  ESP.restart();', '  bewaarReden(reden);\n  delay(100);\n  nepTimerUit();\n  ESP.restart();')
ruil('  server.begin();\n', '''  server.on("/proef", HTTP_GET, []() {  // ?verlies=N (procent), ?vrij=N (kB bruikbaar geheugen overlaten; echte wifi eet ook geheugen)
    if (server.hasArg("verlies")) nepVerlies = server.arg("verlies").toInt();
    if (server.hasArg("doof")) nepDoof = server.arg("doof").toInt();
    if (server.hasArg("crash")) { nepTimerUit(); abort(); }  // een echte crash, voor de herstartmelding in de app (5.60)
    if (server.hasArg("lijst")) {  // waar zit het geheugen: elke geheugenstreek, elk blok in gebruik (grootte), en per taak de kleinste stapelruimte ooit
      extern void nepLijst(bool blokken);
      nepLijst(server.arg("lijst") == "2");
    }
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

if 'bool telMacBekend' in s:  # 5.62: ?tel=IP doet alsof dit de telefoon is (met &houd=1 blijft het MAC-adres bekend)
    ruil('    static void *hap[400];', '''    if (server.hasArg("tel")) {
      kopie(inst.telIp, server.arg("tel").c_str(), sizeof(inst.telIp));
      if (!server.hasArg("houd")) { telMacBekend = false; thuisLaatst = 0; }
    }
    static void *hap[400];''')
    ruil('  if (er) gezienNu();\n', '  ets_printf("AANWEZIG %u s %s er=%d\\n", (unsigned)(millis() / 1000), inst.telIp, er);\n  if (er) gezienNu();\n')
if 'snel' in sys.argv:  # speurversie: vaker ophalen, en Speur.cpp erbij
    shutil.copy(os.path.join(os.path.dirname(__file__), 'Speur.cpp'), doel)
    ruil('  volgende = millis() + 60000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber', '  volgende = millis() + 3000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber')
    ruil('    static void *hap[400];', '    if (server.hasArg("faal")) speurFaal = server.arg("faal").toInt();\n    static void *hap[400];')
    ruil('#include "NepNet.h"', '#include "NepNet.h"\nextern volatile int speurFaal;')
    s = re.sub(r'(OPHAAL_MS\s*=\s*)[^;]+;', r'\g<1>4000;', s, count=1)
if 'vaak' in sys.argv:  # zelfde programma, alleen veel vaker beveiligd verbinden (elke 3 s) en de feed elke 4 s
    ruil('  volgende = millis() + 60000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber', '  volgende = millis() + 3000UL;\n  if (WiFi.status() != WL_CONNECTED) return;\n  if (!inst.noodAmber')
    s = re.sub(r'(OPHAAL_MS\s*=\s*)[^;]+;', r'\g<1>4000;', s, count=1)
    if 'aanwezigVolgende = millis() + 60000;' in s:  # zachter bij tv (tot 5.61)
        ruil('aanwezigVolgende = millis() + 60000;', 'aanwezigVolgende = millis() + 3000;')
    if 'volgende = millis() + 10000;\n  uint8_t was = rtcFeed;' in s:  # 5.62: telefoon controleren
        ruil('volgende = millis() + 10000;\n  uint8_t was = rtcFeed;', 'volgende = millis() + 3000;\n  uint8_t was = rtcFeed;')
    ruil('(wOk ? 15UL * 60 * 1000 : 30UL * 1000)', '3000UL')  # weer elke paar seconden in plaats van elk kwartier
def ruilIn(bestand, a, b, n=1):
    t = open(f'{doel}/{bestand}').read()
    assert t.count(a) == n, (bestand, t.count(a), a)
    open(f'{doel}/{bestand}', 'w').write(t.replace(a, b))
if 'beeld' in sys.argv:  # /proef/beeld = wat er nu op het scherm staat: 128x64 kleuren van 16 bits (de simulator heeft geen paneel)
    ruilIn('Scherm128.h', 'class Scherm128 : public', 'inline uint32_t *proefBeeld = nullptr;\nclass Scherm128 : public')
    ruilIn('Scherm128.h', '    dma_->drawPixel(px, py, kleur);', '    if (proefBeeld) woordZet16(proefBeeld, y * 128 + x, kleur);\n    dma_->drawPixel(px, py, kleur);')
    ruilIn('Scherm128.h', '    if (!vast_ && !(uitstel_ && !kleur)) dma_->fillScreen(kleur);\n', '    if (!vast_ && !(uitstel_ && !kleur)) dma_->fillScreen(kleur);\n    if (!vast_ && !(uitstel_ && !kleur) && proefBeeld) for (int i = 0; i < 4096; i++) ((volatile uint32_t *)proefBeeld)[i] = (uint32_t)kleur << 16 | kleur;\n')
    ruil('  server.on("/proef", HTTP_GET, []() {', '''  proefBeeld = woordPak(16384, false);
  server.on("/proef/beeld", HTTP_GET, []() {
    server.setContentLength(16384);
    server.send(200, "application/octet-stream", "");
    static uint8_t b[1024];
    for (int d = 0; d < 16; d++) {
      for (int i = 0; i < 1024; i++) b[i] = woordLees8(proefBeeld, d * 1024 + i);
      server.sendContent((const char *)b, 1024);
    }
  });
  server.on("/proef", HTTP_GET, []() {''')
for a in sys.argv:
    if a.startswith('ca='):  # nagemaakte Spotify: accounts en api worden vertrouwd met dit test-certificaat (de rest blijft echt)
        ca = open(a[3:]).read()
        t = open(f'{doel}/Extras.h').read()
        i = t.index('bool spVernieuw() {'); j = t.index('// ---------- albumhoes ophalen')
        assert t[i:j].count('veilig.useBuiltinCACertBundle();') == 2
        t = t[:i] + t[i:j].replace('veilig.useBuiltinCACertBundle();', 'veilig.setCACert(PROEF_CA);') + t[j:]
        t = t.replace('veilig.useBuiltinCACertBundle();', 'veilig.setCACert(PROEF_CA);')  # ook de hoezen
        t = t.replace('#pragma once\n', '#pragma once\nstatic const char PROEF_CA[] = R"(' + ca + ')";\n', 1)
        open(f'{doel}/Extras.h', 'w').write(t)
if 'tijd' in sys.argv:  # klok verzetten, echte (meetellende) meldingen en het schermbeeld opvragen (proef/tijd/proef.py)
    ruil('  server.on("/proef", HTTP_GET, []() {', '''  server.on("/proef/tijd", HTTP_GET, []() {  // ?t=unix-tijd
    esp_sntp_stop();
    struct timeval tv = {(time_t)strtoul(server.arg("t").c_str(), nullptr, 10), 0};
    settimeofday(&tv, nullptr);
    server.send(200, "text/plain", "ok");
  });
  server.on("/proef/lees", HTTP_GET, []() {  // wat paneelLees van de panelen teruglees
    uint16_t *b = (uint16_t *)malloc(16384);
    if (!b) { server.send(500, "text/plain", "geen geheugen"); return; }
    for (int i = 0; i < 8192; i++) b[i] = scherm->lees(i & 127, i >> 7);
    server.setContentLength(16384); server.send(200, "application/octet-stream", ""); server.sendContent((const char *)b, 16384); free(b);
  });
  server.on("/proef/melding", HTTP_GET, []() { nepEcht = true; doeTest(server.arg("soort")); nepEcht = false; server.send(200, "text/plain", "ok"); });
  server.on("/proef/scherm", HTTP_GET, []() { server.setContentLength(16384); server.send(200, "application/octet-stream", ""); server.sendContent((const char *)nepBeeld, 16384); });
  server.on("/proef", HTTP_GET, []() {''')
    ruil('#include "NepNet.h"', '#include "NepNet.h"\n#include <esp_sntp.h>\nuint16_t *nepBeeld = (uint16_t *)calloc(8192, 2);\nstatic bool nepEcht = false;')
    ruil('  testBezig = true;  // een test telt', '  testBezig = !nepEcht;  // een test telt')
    h = open(f'{doel}/Scherm128.h').read()
    for a, b in [('class Scherm128 :', 'extern uint16_t *nepBeeld;\nclass Scherm128 :'),
                 ('    dma_->drawPixel(px, py, kleur);', '    if (x < 0 || y < 0 || x > 127 || y > 63) return;\n    nepBeeld[y * 128 + x] = kleur;\n    dma_->drawPixel(px, py, kleur);'),
                 ('dma_->fillScreen(kleur);', '{ dma_->fillScreen(kleur); for (int i = 0; i < 8192; i++) nepBeeld[i] = kleur; }'),
                 ('dma_->clearScreen();', 'dma_->clearScreen(); memset(nepBeeld, 0, 16384);')]:
        assert h.count(a) == 1, a
        h = h.replace(a, b)
    open(f'{doel}/Scherm128.h', 'w').write(h)
if 'traag' in sys.argv:  # 5.62: overgangen 4 s in plaats van 0,45 s, zodat je ze kunt bekijken
    ruil('#define OVERGANG_MS 450', '#define OVERGANG_MS 4000')
    for n in ('#define EFFECTROL_MS 1200 ', '#define ROL_MS 1200 '):  # 5.77 (EFFECTROL_MS sinds 5.89)
        if n in s: ruil(n, n.replace('1200', '12000'))
if 'vlot' in sys.argv:  # 5.61: na 1 minuut weg al een groet, elke 25 s een nieuwskop en elke 20 s nieuwe koppen halen
    ruilIn('Thuis.h', '1200000UL', '60000UL')
    ruilIn('Thuis.h', '180000UL', '15000UL')
    ruilIn('Extras2.h', 't.minuten >= 20 && t.nummers >= 3', 't.minuten >= 1 && t.nummers >= 2')
    ruilIn('Extras2.h', 'NIEUWS_OM = 5UL * 60 * 1000', 'NIEUWS_OM = 25000')
    ruilIn('Extras2.h', 'nieuwsBeurtOm = 180000', 'nieuwsBeurtOm = 20000')
    ruilIn('Extras2.h', 'static uint32_t volgende = 90000;', 'static uint32_t volgende = 15000;')
    ruilIn('Extras2.h', '(haalNieuws() ? 30UL * 60 * 1000 : 5UL * 60 * 1000)', '(haalNieuws() ? 20000 : 5000)')
open(f'{doel}/{naam}.ino', 'w').write(s)
