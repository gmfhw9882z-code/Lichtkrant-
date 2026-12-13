// Eigen P2000-proxy voor Seinpost (Cloudflare Workers, gratis). Haalt de feed hooguit eens per 30 seconden
// op (de feedbeheerder vraagt max. 1x per 30 s, ook als je zelf vaker ververst) en voegt CORS toe,
// zodat Seinpost live meldingen kan lezen. Plak dit in een nieuwe Worker en zet de worker-URL bij
// Meer > Bron van de meldingen > Eigen proxy-adres.
const FEED = "https://p2000.brandweer-berkel-enschot.nl/rss.asp";
const CORS = { "access-control-allow-origin": "*", "access-control-allow-methods": "GET, OPTIONS", "access-control-allow-headers": "*" };

export default {
  async fetch(request, env, ctx) {
    if (request.method === "OPTIONS") return new Response(null, { status: 204, headers: CORS });
    const cache = caches.default, sleutel = new Request("https://seinpost.invalid/p2000-feed");
    let r = await cache.match(sleutel);
    if (!r) {
      const up = await fetch(FEED, { headers: { "user-agent": "Seinpost-proxy/1.0" }, cf: { cacheTtl: 0 } });
      const tekst = await up.text();
      if (!up.ok || !tekst.includes("<item>")) return new Response("feed niet beschikbaar", { status: 502, headers: CORS });
      r = new Response(tekst, { headers: { "content-type": "text/xml; charset=utf-8", "cache-control": "public, max-age=30" } });
      ctx.waitUntil(cache.put(sleutel, r.clone()));
    }
    const h = new Headers(r.headers);
    for (const [k, v] of Object.entries(CORS)) h.set(k, v);
    return new Response(r.body, { status: 200, headers: h });
  },
};
