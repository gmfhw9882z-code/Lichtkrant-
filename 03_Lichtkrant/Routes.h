// De adressen van de webserver (versie 5.61). Met server.on() legt de bibliotheek per adres een object van ruim 130 bytes in het
// werkgeheugen: bij 80 adressen was dat meer dan 10 kB. Hier staan ze in een vaste lijst in het flashgeheugen, met één object ervoor.
#pragma once
#include <WebServer.h>

struct Route {
  const char *pad;
  HTTPMethod soort;
  void (*doe)();
  void (*deel)();  // voor een bestand dat in stukjes binnenkomt, anders nullptr
};

class RouteLijst : public RequestHandler {
public:
  RouteLijst(const Route *lijst, size_t aantal) : lijst_(lijst), aantal_(aantal) {}
  bool canHandle(HTTPMethod soort, const String &pad) override { return zoek(soort, pad); }
  bool canHandle(WebServer &, HTTPMethod soort, const String &pad) override { return zoek(soort, pad); }
  bool canUpload(const String &pad) override { return metDeel(HTTP_POST, pad); }
  bool canUpload(WebServer &, const String &pad) override { return metDeel(HTTP_POST, pad); }
  bool canRaw(const String &) override { return false; }
  bool canRaw(WebServer &s, const String &pad) override { return s.method() != HTTP_GET && metDeel(s.method(), pad); }
  bool handle(WebServer &, HTTPMethod soort, const String &pad) override {
    const Route *r = zoek(soort, pad);
    if (r) r->doe();
    return r;
  }
  void upload(WebServer &, const String &pad, HTTPUpload &) override {
    const Route *r = metDeel(HTTP_POST, pad);
    if (r) r->deel();
  }
  void raw(WebServer &s, const String &pad, HTTPRaw &) override {
    const Route *r = metDeel(s.method(), pad);
    if (r) r->deel();
  }

private:
  const Route *lijst_;
  size_t aantal_;
  const Route *zoek(HTTPMethod soort, const String &pad) const {
    for (size_t i = 0; i < aantal_; i++)
      if ((lijst_[i].soort == HTTP_ANY || lijst_[i].soort == soort) && pad == lijst_[i].pad) return &lijst_[i];
    return nullptr;
  }
  const Route *metDeel(HTTPMethod soort, const String &pad) const {
    const Route *r = zoek(soort, pad);
    return r && r->deel ? r : nullptr;
  }
};
template <size_t N> void zetRoutes(WebServer &s, const Route (&lijst)[N]) { s.addHandler(new RouteLijst(lijst, N)); }
