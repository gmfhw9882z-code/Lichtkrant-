// Test van Nood.h op een gewone computer: g++ -std=c++17 -I../03_Lichtkrant test.cpp && ./a.out nl.json amber.json
#include "Nood.h"
#include <fstream>
#include <sstream>
#include <iostream>
static std::string lees(const char *f){ std::ifstream i(f); std::stringstream s; s<<i.rdbuf(); return s.str(); }
static int fouten=0;
#define CHECK(c) do{ if(!(c)){ printf("FOUT regel %d: %s\n",__LINE__,#c); fouten++; } }while(0)
int main(int argc,char**argv){
  const float LAT=51.69f, LON=5.30f; // Den Bosch
  // 1. unit: tijd, afstand, veelhoek
  CHECK(noodIsoNaarTijd("2026-12-11T20:07:23Z")==1797019643u);
  { const char*a="51.70,5.29 51.70,5.31 51.68,5.31 51.68,5.29"; CHECK(noodVeelhoekDichtbij(a,a+strlen(a),LAT,LON,0)); }
  { const char*a="52.4949,6.2709 52.49552,6.32488 52.42617,6.32714 52.36466,6.33053 52.35947,6.25697"; CHECK(!noodVeelhoekDichtbij(a,a+strlen(a),LAT,LON,10)); }
  { const char*a="51.80,5.29 51.80,5.31 51.75,5.31 51.75,5.29"; CHECK(!noodVeelhoekDichtbij(a,a+strlen(a),LAT,LON,5)); CHECK(noodVeelhoekDichtbij(a,a+strlen(a),LAT,LON,10)); }
  // 2. schoon
  char o[420];
  noodSchoon("Brand in Amsterdam. Blijf uit de rook! Meer informatie op https://www.brandweer.nl/x/y *** English text. See https://a",o,sizeof o);
  printf("[%s]\n",o); CHECK(!strcmp(o,"Brand in Amsterdam. Blijf uit de rook!"));
  noodSchoon("Zoek kind. Kijk op https://a.nl voor foto. Bel 112.",o,sizeof o); printf("[%s]\n",o); CHECK(!strstr(o,"http"));
  // alleen "kijk voor meer informatie op <adres>" gaat weg, de rest van de zin blijft staan (5.54)
  { const char*g[][2]={
      {"Grote brand in Oss. Sluit ramen en deuren en kijk voor meer informatie op https://www.x.nl/y","Grote brand in Oss. Sluit ramen en deuren."},
      {"Grote brand. Blijf binnen, meer informatie op https://x.nl. Bel 112 alleen bij nood.","Grote brand. Blijf binnen. Bel 112 alleen bij nood."},
      {"Kijk op https://x.nl voor meer informatie","Kijk op voor meer informatie"},
      {"Meer informatie op https://x.nl","Meer informatie op https://x.nl"},  // er zou niets overblijven: dan alles laten staan
      {"Rook in Uden. Voor de laatste informatie: https://x.nl *** Smoke in Uden","Rook in Uden."},
      {"Luister naar de informatie van de hulpdiensten, sluit ramen en deuren en blijf binnen. https://x.nl","Luister naar de informatie van de hulpdiensten, sluit ramen en deuren en blijf binnen."},
      {"Geen adres in deze tekst.","Geen adres in deze tekst."}};
    for(auto&r:g){ noodSchoon(r[0],o,sizeof o); if(strcmp(o,r[1])){ printf("FOUT: [%s] werd [%s]\n",r[0],o); fouten++; } } }
  // 3. amber testfeed (officieel voorbeeld uit de PDF)
  const char*vk="[{\"AlertId\":\"99999998\",\"MessageId\":\"99999999\",\"Sender\":\"KindAlarmPortal\",\"Sent\":\"1691152458\",\"State\":\"Actual\",\"Type\":\"Alert\",\"Scope\":\"Public\",\"AlertLevel\":\"5\",\"Location\":{\"Description\":null,\"Latitude\":null,\"Longitude\":null},\"Message\":{\"Title\":\"Voornaam (leeftijd)\",\"Description\":\"Laatst gezien Plaats. Kind \\u00e9\\u00e9n.\",\"DescriptionExt\":\"Vermist\",\"Readmore_URL\":\"https://x\",\"Media_URL\":null,\"Media\":{\"Image\":\"i\",\"SmallImage\":\"j\"}},\"Area\":{\"Description\":\"Amsterdam\",\"Circle\":\"52.373146846702192,4.8923057800325829 5000\",\"CircleKM\":\"52.37,4.89 5\"}}]";
  NoodMelding m[6];
  int n=noodLeesAmber(vk,m,6,LAT,LON,1); CHECK(n==0);                 // Amsterdam is niet bij Den Bosch
  n=noodLeesAmber(vk,m,6,LAT,LON,2); CHECK(n==1&&m[0].soort==N_VERMIST&&!strcmp(m[0].titel,"Voornaam (leeftijd)")); printf("%s | %s | sent %u\n",m[0].titel,m[0].tekst,m[0].sent);
  n=noodLeesAmber(vk,m,6,52.37f,4.9f,1); CHECK(n==1);
  const char*aa="[{\"AlertId\":\"1\",\"Sent\":\"5\",\"Type\":\"Cancel\",\"AlertLevel\":\"10\",\"Message\":{\"Title\":null,\"Description\":\"Sluitbericht AMBER Alert\"},\"Area\":{\"Description\":null,\"Circle\":null}}]";
  n=noodLeesAmber(aa,m,6,LAT,LON,1); CHECK(n==1&&m[0].intrek&&m[0].soort==N_AMBER);
  CHECK(noodLeesAmber("[]",m,6,LAT,LON,1)==0);
  CHECK(noodLeesAmber("",m,6,LAT,LON,1)==0);
  if(argc>2){ std::string s=lees(argv[2]); n=noodLeesAmber(s.c_str(),m,6,LAT,LON,1); printf("amber live: %d\n",n);}
  // 4. nl-alert live
  if(argc>1){ std::string s=lees(argv[1]);
    uint32_t nu=noodIsoNaarTijd("2026-12-11T09:00:00Z");
    NoodMelding a[20];
    int alle=noodLeesNl(s.c_str(),a,20,LAT,LON,2,10,0,0); printf("alle: %d\n",alle); CHECK(alle==20);
    int d=noodLeesNl(s.c_str(),a,20,LAT,LON,1,10,0,0); printf("rond Den Bosch: %d\n",d);
    int g=noodLeesNl(s.c_str(),a,20,LAT,LON,2,10,nu,6); printf("gelden op 11 dec 09:00 (<=6u oud, nog niet verlopen): %d\n",g);
    for(int i=0;i<g;i++) printf(" - %s sent=%u stop=%u: %.140s\n",a[i].id,a[i].sent,a[i].stop,a[i].tekst);
    int r=noodLeesNl(s.c_str(),a,20,52.45f,6.3f,1,10,0,0); printf("rond Raalte: %d\n",r); CHECK(r>=3);
    // afgebroken feed mag niet crashen
    std::string k=s.substr(0,s.size()/2); int t=noodLeesNl(k.c_str(),a,20,LAT,LON,2,10,0,0); printf("afgebroken: %d\n",t); CHECK(t>=1&&t<20);
    char reg[40][22]; int nr=noodRegels(a[0].tekst,reg,40,21); printf("regels: %d, eerste [%s]\n",nr,reg[0]);
    for(int i=0;i<nr;i++) CHECK(strlen(reg[i])<=21);
  }
  printf(fouten?"%d FOUTEN\n":"alles goed\n",fouten); return fouten?1:0; }
