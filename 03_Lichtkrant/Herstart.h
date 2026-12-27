// Herstart.h - van de regel in het herstartlogboek ("b160 software: geheugen op hp40k ... up1449m") naar gewone taal voor de app
// (versie 5.60). Gewone C++, ook te testen op een computer: extra-test/test.cpp.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// HS_ZELF: zelf gevraagd (knop in de app, update), daar meldt de app niets over. HS_BUITEN: stroom, knop of wifi.
enum : uint8_t { HS_ZELF, HS_BUITEN, HS_FOUT };
struct HerstartUitleg { uint8_t soort; const char *tekst, *raad; };

inline HerstartUitleg herstartUitleg(const char *regel) {
  static const struct { const char *begin; HerstartUitleg u; } LIJST[] = {  // de langste van twee die hetzelfde beginnen eerst
    {"software: update", {HS_ZELF, "", ""}},
    {"software: terug naar vorige versie", {HS_ZELF, "", ""}},
    {"software: app", {HS_ZELF, "", ""}},
    {"stroom aan", {HS_BUITEN, "De stroom is eraf geweest.", "Dat ligt aan de stekker, de adapter of een stroomstoring, niet aan het programma."}},
    {"spanning te laag", {HS_BUITEN, "De spanning zakte te ver weg.", "Kijk of de adapter en de stroomdraden goed vastzitten."}},
    {"reset-knop", {HS_BUITEN, "Er is op de resetknop gedrukt.", ""}},
    {"software: wifi 10 min weg", {HS_BUITEN, "De wifi was 10 minuten weg.", "Hij start dan opnieuw op om weer verbinding te krijgen."}},
    {"software: geheugen op", {HS_FOUT, "Het geheugen was op.", ""}},
    {"software: heap kapot", {HS_FOUT, "Er stond iets verkeerds in het geheugen.", ""}},
    {"software: beeld vast", {HS_FOUT, "Het beeld stond 2 minuten stil.", ""}},
    {"software: feed-taak vast", {HS_FOUT, "Het ophalen van meldingen zat 5 minuten vast.", ""}},
    {"software: ota-fout", {HS_FOUT, "Bijwerken vanaf de computer ging mis.", ""}},
    {"software: terug mislukt", {HS_FOUT, "Teruggaan naar de vorige versie lukte niet.", ""}},
    {"crash", {HS_FOUT, "Het programma liep vast (crash).", ""}},
    {"waakhond", {HS_FOUT, "Het programma reageerde niet meer.", ""}},
  };
  if (*regel == 'b') while (*regel && *regel++ != ' ') {}  // het bouwnummer
  for (const auto &l : LIJST) if (!strncmp(regel, l.begin, strlen(l.begin))) return l.u;
  return {HS_FOUT, "De reden is niet bekend.", ""};
}

// Hoeveel minuten stond hij aan voor deze herstart? -1 = niet bekend (na stroomuitval)
inline int herstartMinuten(const char *regel) {
  const char *p = strstr(regel, " up"), *q = p;
  while (q && (q = strstr(q + 1, " up"))) p = q;  // de laatste: de reden kan zelf ook met "up" beginnen (update)
  return p && p[3] >= '0' && p[3] <= '9' ? atoi(p + 3) : -1;
}

// Wat de app nog moet laten zien, tot je op "Begrepen" tikt
struct HerstartStand { uint16_t n; uint32_t wanneer; char regel[100]; };  // wanneer: 0 = nog niet bekend, de klok loopt pas na de start

// Verwerkt de regel van deze start. true = deze regel staat nu in de stand (en 'wanneer' moet nog ingevuld worden).
// Een fout blijft staan als daarna de stekker eruit gaat: anders zag je nooit dat hij gecrasht was.
inline bool herstartErbij(HerstartStand &s, const char *regel) {
  uint8_t soort = herstartUitleg(regel).soort;
  if (soort == HS_ZELF) return false;
  bool oudeFout = s.n && herstartUitleg(s.regel).soort == HS_FOUT;
  if (s.n < 65535) s.n++;
  if (oudeFout && soort != HS_FOUT) return false;
  s.wanneer = 0;
  size_t l = strnlen(regel, sizeof(s.regel) - 1);
  memcpy(s.regel, regel, l);
  s.regel[l] = 0;
  return true;
}
