// ============================================================================
// P2000 Lichtkrant-widget voor Scriptable (iPhone). Gratis, geen Apple-ontwikkelaarsaccount nodig.
// Haalt zelf de P2000-feed op, filtert zoals de lichtkrant (Den Bosch / Rosmalen, Lifeliner in
// Brabant-Noord) en tekent de laatste melding(en) als ledscherm van 128x64 met dezelfde
// dienstkleuren, 5x7-lettertype en striping als de lichtkrant.
// Widget-parameter (optioneel): plaatsen gescheiden door komma, bijv. "Den Bosch, Rosmalen, Vught".
// ============================================================================
const INSTELLING = {
  feed: "https://p2000.brandweer-berkel-enschot.nl/rss.asp",
  plaatsen: ["'s-Hertogenbosch", "Den Bosch", "Rosmalen"],
  regio: ("'s-Hertogenbosch, Den Bosch, Rosmalen, Empel, Vught, Cromvoirt, Helvoirt, Haaren, Heusden, Drunen, " +
    "Vlijmen, Nieuwkuijk, Sint-Michielsgestel, Berlicum, Middelrode, Oss, Berghem, Ravenstein, Uden, Volkel, " +
    "Veghel, Erp, Schijndel, Sint-Oedenrode, Heesch, Nistelrode, Heeswijk-Dinther, Boekel, Cuijk, Haps, Grave, " +
    "Boxmeer, Sint Anthonis, Mill").split(/\s*,\s*/),
  lifelinerCaps: ["0923993", "1420059", "0120901"],
  striping: false,  // parameter "striping" zet de baantjes weer aan
  punten: false,  // parameter "punten": losse ronde ledpunten in plaats van dichte letters
  voertuigen: false,  // parameter "voertuigen": tekeningen van brandweer, politie en helikopter weer aan
  reserve: "https://www.p2000-online.net/p2000.py?aantal=30",
  recentMin: 60,  // ouder dan dit: klok met "LAATSTE: ..." in plaats van de oude melding
  diensten: null,  // bijv. ["brw", "mmt"]: alleen deze diensten
};
const DIENST = {
  ambu: { kort: "AMBU", kleur: [255, 200, 0] },
  brw: { kort: "BRW", kleur: [255, 70, 50] },
  pol: { kort: "POL", kleur: [70, 150, 255] },
  mmt: { kort: "MMT", kleur: [255, 125, 0] },
  meld: { kort: "MELD", kleur: [0, 200, 200] },
};
// striping per dienst: [kleur auto, baan boven, baan onder] (zelfde als de lichtkrant)
const STRIP = {
  pol: [[255, 255, 255], [0, 50, 160], [220, 20, 30]],
  ambu: [[255, 220, 0], [0, 50, 160], [220, 20, 30]],
  mmt: [[255, 220, 0], [0, 50, 160], [220, 20, 30]],
  brw: [[194, 14, 26], [255, 255, 255], [0, 75, 143]],
};
const FONT = "000000000000005f00000007000700147f147f14242a7f2a12231308646236495522500005030000001c2241000041221c00082a1c2a0808083e080800503000000808080808006060000020100804023e5149453e00427f400042615149462141454b311814127f1027454545393c4a49493001710905033649494936064949291e003636000000563600000008142241141414141441221408000201510906324979413e7e1111117e7f494949363e414141227f4141221c7f494949417f090901013e414151327f0808087f00417f41002040413f017f081422417f404040407f0204027f7f0408107f3e4141413e7f090909063e4151215e7f09192946464949493101017f01013f4040403f1f2040201f7f2018207f63140814630304780403615149454300007f4141020408102041417f000004020102044040404040000102040020545454787f484444383844444420384444487f3854545418087e090102081454543c7f0804047800447d40002040443d00007f10284400417f40007c041804787c0804047838444444387c14141408081414187c7c080404084854545420043f4440203c4040207c1c2040201c3c4030403c44281028440c5050503c4464544c44000836410000007f000000413608000000000000";

// ---- eenheden- en voertuigtabellen (overgenomen uit de lichtkrantmonitor) ----
var UDB_DEF="1121010=Ambulance 21-101\n1121020=Ambulance 21-102\n1121040=Ambulance 21-104\n1121050=Ambulance 21-105\n1121060=Ambulance 21-106\n1121070=Ambulance 21-107\n1121080=Ambulance 21-108\n1121090=Ambulance 21-109\n1121110=Ambulance 21-111\n1121120=Ambulance 21-112\n1121130=Ambulance 21-113\n1121220=Ambulance 21-122\n1121230=Ambulance 21-123\n1121260=Ambulance 21-126\n1121290=Ambulance 21-129\n1121310=Ambulance 21-131\n1120341=Rapid Responder 21-341\n1120342=Rapid Responder 21-342\n1121801=OVD-G 801\n1121802=OVD-G 802\n1121803=OVD-G 803\n1121804=OVD-G 804\n1100020=OVD\n1100021=BEROEPSPLOEG\n1170851=KAZERNE DEN BOSCH\n1170855=OFFICIEREN\n1171071=KAZERNE ROSMALEN\n1161051=TS ROSMALEN\n1171051=TS ROSMALEN\n1171052=TS ROSMALEN\n1171061=TS ROSMALEN\n1171062=TS ROSMALEN\n1170011=OVD-D1\n1170001=CVD\n1170002=HOVD\n1170005=AGS\n1170071=TBO\n0923993=Lifeliner 3\n1420059=Lifeliner 2\n0120901=Lifeliner 1";
var UDB={};
function readUdb(t){UDB={};t.split(/\n+/).forEach(function(l){var m=l.match(/^\s*(\d{7})\s*[=:]\s*(.+?)\s*$/);if(m)UDB[m[1]]=m[2]})}
function decodeAmb(reg,num){var d=num.charAt(0),n=+num.slice(1);
 if(d==="1")return{s:"ALS",l:"ALS-ambulance"};if(d==="2")return{s:"AMB",l:"ambulance (middencomplex)"};
 if(d==="3"){if(n<=19)return{s:"SC",l:"special care ambulance"};if(n<=29)return{s:"MOTOR",l:"ambulancemotor"};if(n<=39)return{s:"DEF",l:"ambulance Defensie"};if(n<=79)return{s:"RR",l:"Rapid Responder"};return{s:"RRC",l:"combinatievoertuig RR/OvDG"}}
 if(d==="4")return{s:"ZORG",l:"zorgambulance (laagcomplex)"};if(d==="5")return{s:"RAV",l:"RAV-voertuig (leiding/logistiek)"};
 if(d==="7")return{s:"HA",l:"huisartsvoertuig"};if(d==="8")return{s:"GHOR",l:"GHOR-voertuig"};if(d==="9")return{s:n>=90?"MMT-H":"MMT",l:n>=90?"MMT-helikopter":"MMT-team"};return{s:"EH",l:"eenheid"}}
var BW={TS:"tankautospuit",HV:"hulpverleningsvoertuig",WT:"watertankwagen",AL:"autoladder",HW:"hoogwerker",DA:"dienstauto",OVD:"officier van dienst",HOVD:"hoofdofficier van dienst"};
/* Rapid responder (Yent, 10 dec): "RR" voor het roepnummer, zelfde als ambuNummer() op de ESP32 */
/* Regio's (nummerplan brandweer = nummerplan ambulancezorg), posten Brabant-Noord en ambulance-capcodes: zelfde tabellen als Meldingen.h op de ESP32. */
var REGIO_KORT=["","GRONINGEN","FRIESLAND","DRENTHE","IJSSELLAND","TWENTE","NO-GELDERL","GLD-MIDDEN","GLD-ZUID","UTRECHT","NH-NOORD","ZAANSTREEK","KENNEMERL","AMSTERDAM","GOOI","HAAGLANDEN","HOLL-MIDDEN","RIJNMOND","ZH-ZUID","ZEELAND","MWB","BRAB-NOORD","BRAB-ZO","LIMB-NOORD","LIMB-ZUID","FLEVOLAND","LANDELIJK"];
var POST_BN=["REGIO","","","BERGHEM","BERLICUM","BOEKEL","BOXMEER","BOXTEL","CUIJK","","","","GEFFEN","GRAVE","","HAPS","","HEESCH","HEESWIJK","HELVOIRT","DEN BOSCH","","LIEMPDE","LITH","ROSMALEN","MEGEN","MILL","NISTELRODE","WANROIJ","OEFFELT","ST ANTHONIS","OSS","RAVENSTEIN","ZEELAND","SCHAIJK","SCHIJNDEL","ST-MICHIELSGESTEL","ST-OEDENRODE","UDEN","VEGHEL","VIERLINGSBEEK","ERP","VUGHT","VLIJMEN","HEUSDEN","DRUNEN","CROMVOIRT"];
var BRW_SOORT=["PM","WO","OGS","TS","TS","HW","BB","HV","MAT","CMD"],BRW_SOORT_L=["personen/materieel","waterongevallen","gevaarlijke stoffen","tankautospuit","tankautospuit bos/duin","redvoertuig (hoogwerker/autoladder)","bijzonder brandbestrijdingsmaterieel","hulpverleningsvoertuig","overig materieel","staf/commando"];
var AMBU_VV={"0120":13,"0123":11,"0126":12,"0220":10,"0723":14,"0726":9,"0820":6,"0920":7,"0923":8,"1020":23,"1023":24,"1120":21,"1123":22,"1220":20,"1320":19,"1420":17,"1520":15,"1523":16};
function rrNum(r){var m=r.match(/^(\d{2})-(\d)(\d\d)$/);if(!m)return r;var t=m[2],xx=+m[3],so=t==="3"?(xx<=19?"MICU ":xx<=29?"MOTOR ":xx<=39?"DEF ":"RR "):t==="4"?"ZORG ":"",reg=+m[1];
 return so+r+(reg!==21&&REGIO_KORT[reg]?" "+REGIO_KORT[reg]:"")}
function ambuVanCap(c){var reg=AMBU_VV[c.slice(0,4)];if(!reg||c.length!==7||!/[1-4]/.test(c.charAt(4)))return null;var r=(reg<10?"0":"")+reg+"-"+c.slice(4);return{s:rrNum(r),l:decodeAmb(String(reg),c.slice(4)).l+" "+r+" ("+REGIO_KORT[reg]+")",d:1}}
function unitFromDesc(desc){var m=desc.match(/\b(\d{2})-(\d{3})\b/);if(m&&m[1]==="21"){var v=decodeAmb(m[1],m[2]);return{s:rrNum(m[1]+"-"+m[2]),l:v.l+" "+m[1]+"-"+m[2]}}
 m=desc.match(/lifeliner\s*(\d)/i);if(m)return{s:"LL"+m[1],l:desc};
 return{s:ascii(desc).toUpperCase().slice(0,16),l:desc}}
function unitsFor(m,svc){var out=[],seen={};function add(u){if(!seen[u.s]){seen[u.s]=1;out.push(u)}}
 /* Brandweer (10 dec): roepnummer van 6 cijfers in de tekst, 212432 = 21-2432 (regio 21, post 24, soort 3 = TS, volgnummer 2). Zelfde als brwVoertuigenUitTekst() op de ESP32. */
 if(svc==="brandweer"){(ascii(m.text).match(/\b\d{6}\b/g)||[]).forEach(function(w){var reg=+w.slice(0,2);if(reg<1||reg>25)return;var t=+w.charAt(4),so=w.slice(4)==="90"?"OVD":BRW_SOORT[t],post=+w.slice(2,4),waar=reg===21?(POST_BN[post]||""):REGIO_KORT[reg];add({s:so+" "+w.slice(0,2)+"-"+w.slice(2)+(waar?" "+waar:""),l:BRW_SOORT_L[t]+" "+w.slice(0,2)+"-"+w.slice(2)+(waar?" ("+waar+")":"")})})}
 var brwVoertuig=out.length>0;
 m.caps.forEach(function(c){if(brwVoertuig)return;if(UDB[c]){add(unitFromDesc(UDB[c]));return}if(svc!=="brandweer"){var u=ambuVanCap(c);if(u)add(u)}});
 var T=ascii(m.text).toUpperCase(),re=/\b(TS|HV|WT|AL|HW|DA|HOVD|OVD)[- ]?(\d{1,2}[- ]\d{2,4}|\d{2,4})\b/g,k;
 while((k=re.exec(T))){add({s:k[1]+(/[- ]/.test(k[2])?" ":"-")+k[2],l:(BW[k[1]]||k[1])+" "+k[2]})}
 /* Alleen het roepnummer tonen (geen AMBU/ALS ervoor). BON-02 e.d. is een regiocode van de brandweer, geen voertuig. */
 units(m.text).forEach(function(u){if(/^(TS|HV|WT|AL|HW|DA|HOVD|OVD)\b/.test(u)||/^B[A-Z]{2}[- ]\d{2}$/.test(u))return;add({s:rrNum(u.replace(/^[A-Z]+[- ]/,"")),l:u})});
 return out}
function units(t){var m=ascii(t).toUpperCase().match(/\b[A-Z]{2,5}[- ]\d{1,3}(?:[- ]\d{2,4})?\b/g)||[],o=[];m.forEach(function(x){if(!/^RIT/.test(x)&&o.indexOf(x)<0)o.push(x)});return o}
readUdb(UDB_DEF);
const AMBU_GROOT=["l...............LLLHll............", ".YYYYYYYYYYYYYYYYYYYYYY...........", ".YYYYYYYYYYYYYYYYYYYYYYW..........", ".RRRRRRRRRRRRRRRRRRRRRYWW.........", ".YWWBWWWWYWWWWWWYWWWWWYWWW........", ".YWBBBWWWYWWWWWWYWWWWWYWWWW.......", ".YWWBWWWWYWWWWWWYWWWWWYWWWWW......", ".YWWWWWWWYWWWWWWYWWWWWYWWWWWW.....", ".YYYYYYYYYYYYYYYYYYYYYYYYYYYYYY...", ".TYBYBYBYBYYYYYBBYYBBYYBBYYBBYYBB.", ".TYYYYYYYYYYYYBBYYBBYYBBYYBBYYBBFF", ".TYYYYYYYYYYYYRYYRRYYRRYYRRYYRRYYO", ".YY.......YYYYYYRRYYR.......RRYYRm", ".YY.......YYYYYRRYYRR.......RYYRRY", "..Y.......YYYYRRYYRRY.......YYRRY.", "..................................", ".................................."];
const AMBU_KLEIN=["l........LLHll........", ".YYYYYYYYYYYYY........", ".RRRRRRRRRRRRYW.......", ".YWBWWYWWWYWWYWW......", ".YBBBWYWWWYWWYWWW.....", ".YWBWWYWWWYWWYWWWW....", ".YYYYYYYYYYYYYYYYYY...", ".TYYYYYYYBBYYBBYYBBYFF", ".TYBYBBYYRYYRRYYRRYYRO", ".Y.....YYYYRRY.....RRm", ".......YYYRRYY.....RY.", "......................"];
const WIEL_GROOT=[[".DDD.", "DHCHD", "DHCHD", "DHCHD", ".DDD."], [".DDD.", "DHHCD", "DHCHD", "DCHHD", ".DDD."], [".DDD.", "DHHHD", "DCCCD", "DHHHD", ".DDD."], [".DDD.", "DCHHD", "DHCHD", "DHHCD", ".DDD."]];
const WIEL_KLEIN=[["DCD", "DHD", "DCD"], ["DDC", "DHD", "CDD"], ["DDD", "CHC", "DDD"], ["CDD", "DHD", "DDC"]];
const AMBU_KLEUR={Y:"#ffdc00",R:"#ff0000",T:"#ff0000",B:"#003cff",W:"#23375f",F:"#ffffff",O:"#ff7800",S:"#6e6e6e",H:"#aaaaaa",D:"#3c3c3c",C:"#3c3c3c"};
/* Brandweer, politie en Lifeliner: zelfde tekeningen als op de ESP32 (spr.py) */
const VOERTUIG_SPR={"BG":["...SSSSSSSSSSSSSSSSSSS...LLLHlll..","...S..S..S..S..S..S..S.QQQQQQQQQQ.",".QQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQQ",".QAAAAAAQAAAAAAQAAAAAAQQWWWWQWWWWQ",".QaaaaaaQaaaaaaQaaaaaaQQWWWWQWWWWW",".QAAAAAAQAAAAAAQAAAAAAQQWWWWQWWWWW",".QaaaaaaQaaaaaaQaaaaaaQQWWWWQWWWWQ",".QAAAAAAQAAAAAAQAAAAAAQQQQQQQQQQQQ",".QaaaaaaQaaaaaaQaaaaaaQQQQQQQQQQQQ",".QQwwwQQQwwwQQQwwwQQQwwwQQQwwwQQQw","TQQQwwwQQQwwwQQQwwwQQQwwwQQQwwwQQF","TQQbbbQQQbbbQQQbbbQQQbbbQQQbbbQQQO",".QQ.......QQQQQQQQQQQ.........QQQm",".QQ.......SSSSSSSSSSS.........SSSS","..................................","..................................",".................................."],"BK":["..SSSSSSSSSSSS..LLHll.",".QQQQQQQQQQQQQQQQQQQQQ",".QAAAAAQAAAAAAQQWWWQWW",".QaaaaaQaaaaaaQQWWWQWW",".QAAAAAQAAAAAAQQWWWQWW",".QaaaaaQaaaaaaQQQQQQQQ","TwwQQQwwwQQQwwwQQQwwwF",".bQQQbbbQQQbbbQQQbbbQO",".QQQQQQQQQQQQQQQQQQQQm",".Q.....SSSSSSS.....QQQ","......................","......................"],"PG":["..................................","..................................","..................................","..................................","..................................","............LLLHlll...............",".....PPPPPPPPPPPPPPPPPP...........","....PWWWWPWWWWWWWPWWWWWP..........","...PWWWWWPWWWWWWWPWWWWWWP.........","..PWWWWWWPWWWWWWWPWWWWWWWWPP......",".PPPPPPPPPuuPPPPuuPPPPuuPPPPuuPP..",".TP.......uuooPPuuooP.......uuooPF",".TP.......uooPPuuooPP.......uooPPO",".PP.......PooPPPPooPP.......PooPPm",".KK.......KKKKKKKKKKK.......KKKKKK","..................................",".................................."],"PK":["......................","......................","........LLHll.........","....PPPPPPPPPP........","...PWWWPWWWWPWWP......","..PWWWWPWWWWPWWWWPP...",".PPPPPPPuuPPPPuuPPPPu.",".TPPPPPPuuooPPuuooPPuF",".P.....PPooPPP.....PPO",".K.....KKKKKKK.....KKK","......................","......................"],"HG":["..................................","..................................","Lg..................SHS...........",".gg...............gDggDg..........",".gg............gggggggggggg.......",".ggg.........gggggggggggggggg.....",".ggg........ggggWWgWWWWgWWWWWgg...","gSSSg.g....gggggWWgWWWWgWWWWWWWg..","gSHSgggggggggggggggWWWWgWWWWWWWWg.","gSSSg.ggggggggggggggggggggWWWWWWWK",".ggg..g.....ggggggbgBBgRRgBBgRKKK.","..g...........ggggggBgRRgBBgRRg...",".................ggggRRgBBgR......",".................D..l......D......",".................D.........D....D.","..............DDDDDDDDDDDDDDDDDD..",".................................."],"HK":["......................","L............SSS......","gg.........gggggg.....",".g.......ggWgWWgWWg...","gSg.....gggggWWgWWWW..","gSgggggggggggggggWWWW.",".g...gggggggggBgRgBggK","..........gggBgRgBgKK.","............ggRgBg....","...........D..l...D..D",".........DDDDDDDDDDDD.","......................"],"RG":[[1,8,33],[1,12,30],[1,17,25],[1,12,30]],"RK":[[0,6,21],[0,9,19],[0,12,16],[0,9,19]]};
const VOERTUIG_KLEUR={Q:"#c20e1a",A:"#9696a0",a:"#6e6e78",w:"#ffffff",b:"#004b8f",P:"#ebebeb",K:"#3c3c3c",g:"#cdeb00",u:"#0032aa",o:"#dc141e"};


// ------------------------------------------------------------------ feed lezen en filteren
const teken1 = (n) => (n >= 32 && n <= 0x10ffff ? String.fromCodePoint(n) : " ");
const ontsnap = (s) => s.replace(/&#x([0-9a-f]{1,6});/gi, (m, n) => teken1(parseInt(n, 16))).replace(/&#(\d{1,7});/g, (m, n) => teken1(+n)).replace(/&nbsp;/g, " ").replace(/&apos;/g, "'").replace(/&quot;/g, '"').replace(/&lt;/g, "<").replace(/&gt;/g, ">").replace(/&amp;/g, "&");
const norm = (s) => s.toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "").replace(/['\u2019`]/g, "").replace(/[^a-z0-9]+/g, " ").trim();
const ascii = (s) => s.normalize("NFD").replace(/[\u0300-\u036f]/g, "");
function vindPlaats(tekst, lijst) {
  const n = " " + norm(tekst) + " ";
  for (const p of lijst) { const q = norm(p); if (q && n.includes(" " + q + " ")) return p; }
  return null;
}
// Reservebron (p2000-online.net, HTML): één melding per tabelregel, capcodes in de regels erna.
function leesReserve(html) {
  const out = [];
  for (const stuk of html.split('<td class="DT">').slice(1)) {
    const dt = /^(\d\d)-(\d\d)-(\d{4}) (\d\d):(\d\d):(\d\d)/.exec(stuk);
    const md = /<td class="Md[^"]*">([\s\S]*?)<\/td>/.exec(stuk);
    if (!dt || !md) continue;
    const kl = /<td class="(Am|Br|Po)/.exec(stuk);
    const caps = [...stuk.matchAll(/class="Oms\w*">(\d{6,7})\b/g)].map((x) => ("0000000" + x[1]).slice(-7));
    out.push({ tijd: dt[4] + ":" + dt[5], tekst: ontsnap(md[1]).trim(), caps, hint: kl ? { Am: "ambu", Br: "brw", Po: "pol" }[kl[1]] : "",
      wanneer: new Date(+dt[3], +dt[2] - 1, +dt[1], +dt[4], +dt[5], +dt[6]) });
  }
  const kaart = new Map();  // zelfde melding in meerdere regels samenvoegen
  for (const r of out) {
    const k = r.tijd + "|" + r.tekst;
    if (!kaart.has(k)) kaart.set(k, r); else for (const c of r.caps) if (!kaart.get(k).caps.includes(c)) kaart.get(k).caps.push(c);
  }
  return [...kaart.values()];
}
function leesFeed(xml) {
  if (!xml.includes("<item>") && xml.includes('class="DT"')) return leesReserve(xml);
  const rijen = [];
  const items = xml.split("<item>").slice(1);
  for (const it of items) {
    const t = /<title>([\s\S]*?)<\/title>/.exec(it), d = /<pubDate>([\s\S]*?)<\/pubDate>/.exec(it);
    if (!t) continue;
    const titel = ontsnap(t[1]).trim();
    const m = /^(\d{7})\s+-\s+([\s\S]*)$/.exec(titel);
    const pub = d ? d[1].trim() : "";
    const hm = /(\d\d:\d\d)/.exec(pub);
    rijen.push({ cap: m ? m[1] : "", tekst: (m ? m[2] : titel).trim(), tijd: hm ? hm[1] : "", wanneer: pub ? new Date(pub) : null });
  }
  // zelfde tekst op dezelfde tijd (meerdere capcodes) = één melding
  const kaart = new Map();
  for (const r of rijen) {
    const k = r.tijd + "|" + r.tekst;
    if (!kaart.has(k)) kaart.set(k, { tijd: r.tijd, tekst: r.tekst, wanneer: r.wanneer, caps: [] });
    if (r.cap) kaart.get(k).caps.push(r.cap);
  }
  return [...kaart.values()]; // nieuwste eerst, zoals in de feed
}
const GRIP = /(^|[^a-z0-9])grip(?![a-z])/i;
const spoed = (m) => !!(m.crit || m.grip || m.dienst === "mmt" || ["A0", "A1", "P1"].includes(m.prio));
function beoordeel(m, inst) {
  const t = m.tekst.trim();
  let dienst = "meld", prio = "", x;
  if ((x = /^(A0|A1|A2|B1|B2)\b/i.exec(t))) { dienst = "ambu"; prio = x[1].toUpperCase(); }
  else if ((x = /^P\s?([1-3])\b/i.exec(t))) { dienst = "brw"; prio = "P" + x[1]; }
  else if (/\bAMBU\b/i.test(t)) dienst = "ambu";
  if (m.hint === "pol" && !prio) dienst = "pol";
  if (!prio && (/politie/i.test(t) || m.caps.some((c) => c.startsWith("113")))) dienst = "pol";  // "ass. politie" in een P1 of A1 is geen politiemelding
  const crit = prio === "A0" || /reanimat/i.test(t);
  const ll = m.caps.some((c) => inst.lifelinerCaps.includes(c)) || /lifeliner|traumaheli|\bmmt\b/i.test(t);
  const stad = vindPlaats(t, inst.plaatsen);
  if (ll) {
    const plaats = stad || vindPlaats(t, inst.regio);
    if (!plaats) return null;
    return { ...m, dienst: "mmt", prio, crit, plaats, grip: GRIP.test(t) };
  }
  if (!stad) return null;
  return { ...m, dienst, prio, crit, grip: GRIP.test(t), plaats: stad, vws: dienst === "ambu" && !crit && (/(^|[^a-z])vws([^a-z]|$)/i.test(t) || /voorwaarde/i.test(t)) };
}
function plaatsNaam(p) { const n = norm(p); return n === "s hertogenbosch" || n === "den bosch" ? "DEN BOSCH" : ascii(p).toUpperCase(); }
function omschrijving(m) {
  let s = ascii(m.tekst).toUpperCase();
  s = s.replace(/^(A0|A1|A2|B1|B2|P\s?[1-3])\b/, "").replace(/\bREGIO\s*\d+\b/g, "").replace(/\bB[A-Z]{2}-\d{2}\b/g, "");
  s = s.replace(/\b(TS|HV|WT|AL|HW|DA|HOVD|OVD)[- ]?\d{1,2}[- ]\d{2,4}\b/g, "").replace(/\bAMBU\b/g, "").replace(/\bVWS\b/g, "").replace(/\(VWS\)/g, "").replace(/VOORWAARDE\w*/g, "");
  s = s.replace(new RegExp(ascii(m.plaats).toUpperCase().replace(/[.*+?^${}()|[\]\\'-]/g, ".?"), "g"), "");
  s = s.replace(/\b\d{4}\s?[A-Z]{2}\b/g, "").replace(/\b\d{3,}\b/g, "").replace(/\b\d{2}-\d{3,4}\b/g, "").replace(/\bRIT:?/g, "").replace(/\bBON\b/g, "");
  s = s.replace(/\b[A-Z]{6}\s*$/, "").replace(/\s+/g, " ").replace(/^[\s\-:\/]+|[\s\-:\/]+$/g, "");
  const lang = { ambu: "AMBULANCE", brw: "BRANDWEER", pol: "POLITIE", mmt: "LIFELINER", meld: "MELDING" };
  return s || lang[m.dienst];
}
function leeftijd(m, nu) {
  if (!m.wanneer || isNaN(m.wanneer)) return "";
  const min = Math.max(0, Math.round((nu - m.wanneer.getTime()) / 60000));
  if (min < 1) return "NU";
  if (min < 60) return min + " MIN GELEDEN";
  if (min < 1440) return Math.floor(min / 60) + " UUR GELEDEN";
  return Math.floor(min / 1440) + (min < 2880 ? " DAG GELEDEN" : " DAGEN GELEDEN");
}

// ------------------------------------------------------------------ ledscherm (128 breed) tekenen
class Scherm {
  constructor(h) { this.W = 128; this.H = h; this.px = new Array(128 * h).fill(null); }
  zet(x, y, k) {
    if (typeof k === "string") k = [1, 3, 5].map((i) => parseInt(k.substr(i, 2), 16));
    if (x >= 0 && x < this.W && y >= 0 && y < this.H) this.px[y * this.W + x] = k; }
  rect(x, y, w, h, k) { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) this.zet(x + i, y + j, k); }
  breedte(s, sz) { return s.length ? s.length * 6 * sz - sz : 0; }
  tekst(s, x, y, sz, k) {
    for (let i = 0; i < s.length; i++) {
      let c = s.charCodeAt(i); if (c < 32 || c > 126) c = 32;
      const g = (c - 32) * 10, cx = x + i * 6 * sz;
      for (let col = 0; col < 5; col++) {
        const b = parseInt(FONT.substr(g + col * 2, 2), 16);
        for (let r = 0; r < 7; r++) if ((b >> r) & 1) this.rect(cx + col * sz, y + r * sz, sz, sz, k);
      }
    }
  }
  striping(dienst, x0, y0, w, h) {
    const k = STRIP[dienst]; if (!k || w < 8) return;
    for (let y = y0; y < y0 + h; y++) for (let x = x0; x < x0 + w; x++) {
      const r = y - y0, u = (x - x0) + (r >> 1);
      const boven = r < h - 2 && u % 9 < 3, onder = r >= h - 4 && (u + 6) % 9 < 3;
      this.zet(x, y, boven ? k[1] : onder ? k[2] : k[0]);
    }
  }
}
const WIT = [255, 255, 255], GRIJS = [150, 150, 150], AMBER = [200, 130, 50];
function regels20(s) { // twee vaste regels van max 20 tekens; past het niet, dan afkappen met ..
  const r = ["", ""]; let n = 0;
  for (const w of s.split(" ")) {
    const kop = w.length > 20 ? w.slice(0, 20) : w;
    if (n < 2 && (r[n] ? r[n] + " " : "").length + kop.length <= 20) r[n] = r[n] ? r[n] + " " + kop : kop;
    else if (n === 0) { n = 1; r[1] = kop; }
    else { if (r[1].length > 18) r[1] = r[1].slice(0, 18); r[1] += ".."; break; }
  }
  return r;
}
function kortLeeftijd(m, nu) {
  if (!m.wanneer || isNaN(m.wanneer)) return "";
  const min = Math.max(0, Math.round((nu - m.wanneer.getTime()) / 60000));
  return min < 1 ? "NU" : min < 60 ? min + " MIN" : min < 1440 ? Math.floor(min / 60) + " UUR" : Math.floor(min / 1440) + (min < 2880 ? " DAG" : " DAGEN");
}
// Voertuig rechtsonder (zelfde tekeningen als de lichtkrant, stilstaand; zwaailicht aan bij spoed)
function tekenVoertuig(sc, y0, x0, dienst, zwaai) {
  const w = 126 - x0; if (w < 30) return;
  const heli = dienst === "mmt", groot = w >= 44, W = groot ? 34 : 22, H = groot ? 17 : 12, vx = 126 - W, vy = 62 - H;
  const V = VOERTUIG_SPR;
  const pl = dienst === "brw" ? (groot ? V.BG : V.BK) : dienst === "pol" ? (groot ? V.PG : V.PK) : heli ? (groot ? V.HG : V.HK) : (groot ? AMBU_GROOT : AMBU_KLEIN);
  const zet = (x, y, k) => { if (x >= x0 && x <= 125 && y >= 43 && y <= 61) sc.zet(x, y0 + y, k); };
  const ambuK = (t) => (t === "L" ? (zwaai ? "#0046ff" : "#3c3c3c") : t === "l" ? "#3c3c3c" : t === "m" ? "#191919" : AMBU_KLEUR[t]);
  const kleur = (t) => VOERTUIG_KLEUR[t] || (heli && (t === "L" || t === "l") ? (t === "L" ? "#ff0000" : "#ffffff") : ambuK(t));
  for (let r = 0; r < H; r++) for (let c = 0; c < W; c++) { const t = (pl[r] || "")[c] || "."; if (t !== ".") zet(vx + c, vy + r, kleur(t)); }
  if (heli) { const ro = (groot ? V.RG : V.RK)[0]; for (let x = ro[1]; x <= ro[2]; x++) zet(vx + x, vy + ro[0], "#969696"); return; }
  const st = (groot ? WIEL_GROOT : WIEL_KLEIN)[0], n5 = groot ? 5 : 3;
  for (let n = 0; n < 2; n++) {
    const wx = vx + (groot ? (n ? 22 : 4) : (n ? 15 : 3)), wy = vy + (groot ? 12 : 9);
    st.forEach((rr, r) => { for (let c = 0; c < n5; c++) if (rr[c] !== ".") zet(wx + c, wy + r, ambuK(rr[c])); });
  }
}
function tekenMelding(sc, y0, m, nu, opties) {
  const k = DIENST[m.dienst].kleur;
  const balk = spoed(m) && opties.spoedBalk !== false, tk = balk ? [0, 0, 0] : k;  // dringend: gekleurde balk met zwarte letters
  if (balk) sc.rect(0, y0, 128, 11, k);
  sc.tekst(DIENST[m.dienst].kort + " " + m.tijd, 2, y0 + 2, 1, tk);
  const pr = (m.vws ? "VWS" : "") + (m.vws && m.prio ? " " : "") + m.prio;
  const xp = 126 - sc.breedte(pr, 1);
  if (pr) sc.tekst(pr, xp, y0 + 2, 1, tk);
  sc.rect(2, y0 + 11, 124, 1, k);
  sc.rect(2, y0 + 41, 124, 1, k);
  if (opties.striping && m.dienst !== "meld") sc.striping(m.dienst, 66, y0 + 2, pr ? Math.min(44, xp - 3 - 66) : 44, 7);
  const svc = { ambu: "ambulance", brw: "brandweer", pol: "politie", mmt: "lifeliner", meld: "overig" }[m.dienst];
  let eh = m.dienst === "pol" ? ["PERSINFORMATIE"] : unitsFor({ text: m.tekst, caps: m.caps }, svc).map((u) => u.s);
  const ouder = kortLeeftijd(m, nu), wA = 124 - (ouder ? sc.breedte(ouder, 1) + 6 : 0);
  let delen = eh.length ? eh : ["EENHEID ONBEKEND"];
  const breed = () => sc.breedte(delen.join("  "), 1) > wA;
  if (breed()) delen = delen.map((u) => u.replace(/(\d)\s+\D+$/, "$1"));  // te breed: eerst de plaatsnamen weg
  while (delen.length > 1 && breed()) delen = delen.slice(0, -1);  // dan hele eenheden, nooit een half woord
  if (delen.length === 1 && eh.length && sc.breedte(eh[0], 1) <= wA) delen = [eh[0]];  // past de plaats er dan toch bij, dan tonen
  const ehTekst = delen.join("  ").slice(0, Math.floor((wA + 1) / 6));
  sc.tekst(ehTekst, 2, y0 + 14, 1, eh.length ? WIT : GRIJS);
  if (ouder) sc.tekst(ouder, 126 - sc.breedte(ouder, 1), y0 + 14, 1, GRIJS);
  let p = plaatsNaam(m.plaats);
  if (sc.breedte(p, 2) <= 124) sc.tekst(p, 2, y0 + 24, 2, WIT);
  else sc.tekst(p.slice(0, 20), 2, y0 + 28, 1, WIT);
  const r = regels20(omschrijving(m));
  sc.tekst(r[0], 2, y0 + 44, 1, WIT);
  if (r[1]) sc.tekst(r[1], 2, y0 + 53, 1, WIT);
  const vrij = Math.max(2 + sc.breedte(r[0], 1), r[1] ? 2 + sc.breedte(r[1], 1) : 2);
  if (opties.voertuigen && m.dienst !== "ambu" && 126 - (vrij + 3) >= 30 && !m.vws) {
    const zwaai = m.crit || m.prio === "A1" || m.prio === "P1" || m.dienst === "mmt" || m.dienst === "pol";
    tekenVoertuig(sc, y0, vrij + 3, m.dienst, zwaai);
  }
  if (m.crit) { const rood = [255, 0, 0]; sc.rect(0, y0, 128, 2, rood); sc.rect(0, y0 + 62, 128, 2, rood); sc.rect(0, y0, 2, 64, rood); sc.rect(126, y0, 2, 64, rood); }
}
const WD = ["ZO", "MA", "DI", "WO", "DO", "VR", "ZA"], MO = ["JAN", "FEB", "MRT", "APR", "MEI", "JUN", "JUL", "AUG", "SEP", "OKT", "NOV", "DEC"];
function tekenRust(sc, y0, nu, onder, kleur, telling) {
  const d = new Date(nu), hm = ("0" + d.getHours()).slice(-2) + ":" + ("0" + d.getMinutes()).slice(-2);
  const mid = (t, y, k) => sc.tekst(t, Math.floor((128 - sc.breedte(t, 1)) / 2), y0 + y, 1, k);
  sc.tekst(hm, Math.floor((128 - sc.breedte(hm, 3)) / 2), y0 + 6, 3, [255, 170, 60]);
  mid(WD[d.getDay()] + " " + d.getDate() + " " + MO[d.getMonth()], 31, AMBER);
  if (telling) mid(telling, 42, AMBER);
  if (onder) mid(onder, 53, kleur || AMBER);
}
function maakOverzicht(meldingen, n, nu) {  // regels: tijd, prio, plaats, in de kleur van de dienst
  const sc = new Scherm(64 * n), rijen = Math.floor((64 * n - 2) / 10);
  meldingen.slice(0, rijen).forEach((m, i) => {
    const y = 3 + i * 10, k = DIENST[m.dienst].kleur;
    if (spoed(m)) sc.rect(0, y - 2, 128, 10, k);
    const tk = spoed(m) ? [0, 0, 0] : k;
    sc.tekst(m.tijd, 2, y, 1, tk); sc.tekst(m.prio || (m.dienst === "mmt" ? "MMT" : "--"), 36, y, 1, tk);
    sc.tekst(plaatsNaam(m.plaats).slice(0, 12), 56, y, 1, spoed(m) ? [0, 0, 0] : WIT);
  });
  if (!meldingen.length) tekenRust(sc, 0, nu, "GEEN MELDINGEN", AMBER, "");
  return sc;
}
// n = aantal meldingen onder elkaar (1 = klein/middel, 2 = groot). fout = tekst bij geen verbinding.
function maakScherm(meldingen, n, nu, fout, opties, rustTekst, telling) {
  const sc = new Scherm(64 * n);
  for (let i = 0; i < n; i++) {
    const y0 = i * 64;
    if (meldingen[i]) tekenMelding(sc, y0, meldingen[i], nu, opties);
    else if (i === 0) tekenRust(sc, y0, nu, fout ? "GEEN VERBINDING" : rustTekst, fout ? [255, 0, 0] : AMBER, telling);
    else tekenRust(sc, y0, nu, "", AMBER, "");
  }
  return sc;
}
function verwerk(xml, inst, n) {
  const meldingen = [];
  const lijst = leesFeed(xml).sort((a, b) => (b.wanneer ? b.wanneer.getTime() : 0) - (a.wanneer ? a.wanneer.getTime() : 0));
  for (const m of lijst) { const b = beoordeel(m, inst); if (b && (!inst.diensten || inst.diensten.includes(b.dienst))) meldingen.push(b); if (meldingen.length >= n) break; }
  return meldingen;
}


// ------------------------------------------------------------------ geschiedenis (de feed houdt maar ~15 minuten bij)
function bewaarHistorie(fm, nieuw, nu) {
  const pad = fm.joinPath(fm.documentsDirectory(), "p2000-historie.json");
  let oud = [];
  try { if (fm.fileExists(pad)) oud = JSON.parse(fm.readString(pad)).map((m) => ({ ...m, wanneer: m.wanneer ? new Date(m.wanneer) : null })); } catch (e) { oud = []; }
  const kaart = new Map();
  for (const m of [...nieuw, ...oud]) {
    const k = m.tijd + "|" + m.tekst;
    if (!kaart.has(k)) kaart.set(k, { ...m, caps: [...(m.caps || [])] });
    else for (const c of m.caps || []) if (!kaart.get(k).caps.includes(c)) kaart.get(k).caps.push(c);
  }
  const week = nu - 7 * 24 * 3600 * 1000;
  const alle = [...kaart.values()].filter((m) => !m.wanneer || isNaN(m.wanneer) || m.wanneer.getTime() > week)
    .sort((a, b) => (b.wanneer ? b.wanneer.getTime() : 0) - (a.wanneer ? a.wanneer.getTime() : 0)).slice(0, 80);
  try { fm.writeString(pad, JSON.stringify(alle)); } catch (e) { /* geschiedenis is bijzaak */ }
  return alle;
}

// ------------------------------------------------------------------ plek zoeken en kaartje (nooit bij ambulance)
const STRAATEINDE = /(WEG|STRAAT|LAAN|PLEIN|DIJK|SINGEL|KADE|STEEG|PAD|HOF|PARK|BAAN|DREEF|GRACHT|MARKT|BRUG|RING|PLANTSOEN|VAART|STEDE|ERF|POORT|HOEK|SCHANS|WAL|BERG|KAMP|WEIDE|TUIN|DAL|VELD)$/;
function straatKandidaten(m) {
  const w = ascii(m.tekst).toUpperCase().replace(/[^A-Z\- ]/g, " ").split(/\s+/).filter((x) => x.length >= 5);
  return w.filter((x) => STRAATEINDE.test(x)).slice(0, 3);
}
function afstandKm(a, b, c, d) { const r = Math.PI / 180, x = (c - a) * 111, y = (d - b) * 111 * Math.cos(a * r); return Math.sqrt(x * x + y * y); }
async function zoekPlek(m, fm) {
  if (m.dienst === "ambu" || m.dienst === "meld") return null;  // ambulance: nooit een kaartje (privacy)
  const pad = fm.joinPath(fm.documentsDirectory(), "p2000-geo.json");
  let cache = {}; try { if (fm.fileExists(pad)) cache = JSON.parse(fm.readString(pad)); } catch (e) { cache = {}; }
  for (const straat of straatKandidaten(m)) {
    const sl = straat + "|" + norm(m.plaats);
    const was = cache[sl];  // [lat, lon], of {t} = toen niet gevonden (of geen verbinding): na een dag opnieuw proberen
    if (!Array.isArray(was) && !(was && Date.now() - was.t < 86400000)) {
      cache[sl] = { t: Date.now() };
      try {
        const r = await Location.geocode(straat.toLowerCase() + ", " + (plaatsNaam(m.plaats) === "DEN BOSCH" ? "Den Bosch" : ascii(m.plaats)) + ", Nederland", "nl_NL");
        if (r && r[0] && afstandKm(r[0].latitude, r[0].longitude, 51.7, 5.4) < 70) cache[sl] = [r[0].latitude, r[0].longitude];
      } catch (e) { /* geen plek gevonden */ }
      try { fm.writeString(pad, JSON.stringify(cache)); } catch (e) { /* cache is bijzaak */ }
    }
    if (Array.isArray(cache[sl])) return { lat: cache[sl][0], lon: cache[sl][1], straat };
  }
  return null;
}
function tegelXY(lat, lon, z) {
  const n = Math.pow(2, z), r = (lat * Math.PI) / 180;
  return { x: ((lon + 180) / 360) * n, y: ((1 - Math.log(Math.tan(r) + 1 / Math.cos(r)) / Math.PI) / 2) * n };
}
// Kaartje van OpenStreetMap-tegels (2x vergroot zodat straatnamen leesbaar zijn), rode stip op de plek.
async function tekenKaart(dc, plek, x0, y0, w, h) {
  const z = 16, T = 512, t = tegelXY(plek.lat, plek.lon, z), cx = t.x * T, cy = t.y * T;
  const links = cx - w / 2, boven = cy - h / 2;
  for (let tx = Math.floor(links / T); tx <= Math.floor((links + w) / T); tx++)
    for (let ty = Math.floor(boven / T); ty <= Math.floor((boven + h) / T); ty++) {
      try {
        const rq = new Request("https://tile.openstreetmap.org/" + z + "/" + tx + "/" + ty + ".png");
        rq.headers = { "User-Agent": "P2000-widget-persoonlijk/1.0" };
        const img = await rq.loadImage();
        dc.drawImageInRect(img, new Rect(x0 + tx * T - links, y0 + ty * T - boven, T, T));
      } catch (e) { /* tegel mist: grijs laten */ }
    }
  dc.setFillColor(new Color("#ffffff")); dc.fillEllipse(new Rect(x0 + w / 2 - 22, y0 + h / 2 - 22, 44, 44));
  dc.setFillColor(new Color("#e01020")); dc.fillEllipse(new Rect(x0 + w / 2 - 16, y0 + h / 2 - 16, 32, 32));
}
// Scrollbare lijst (alleen als je op de widget tikt en het script in Scriptable opent)
async function toonLijst(lijst, nu, fm) {
  const tabel = new UITable(); tabel.showSeparators = true;
  const kop = new UITableRow(); kop.isHeader = true; kop.backgroundColor = new Color("#000000");
  const kt = kop.addText("P2000 Den Bosch en Rosmalen"); kt.titleColor = new Color("#ffffff"); tabel.addRow(kop);
  if (!lijst.length) {
    const r = new UITableRow(); r.height = 80; r.backgroundColor = new Color("#000000");
    const c = r.addText("Nog geen meldingen opgeslagen", "De feed houdt maar ongeveer 15 minuten bij. Zodra er een melding voor jouw plaatsen komt, wordt die hier bewaard (een week).");
    c.titleColor = new Color("#ffffff"); c.subtitleColor = new Color("#aaaaaa"); tabel.addRow(r);
  }
  for (const m of lijst.slice(0, 40)) {
    const rij = new UITableRow(); rij.height = 64; rij.backgroundColor = new Color("#000000");
    const k = DIENST[m.dienst].kleur, hex = "#" + k.map((v) => ("0" + v.toString(16)).slice(-2)).join("");
    const c = rij.addText(DIENST[m.dienst].kort + (m.prio ? " " + m.prio : "") + "  " + m.tijd + "  " + plaatsNaam(m.plaats), omschrijving(m) + (leeftijd(m, nu) ? "  ·  " + leeftijd(m, nu) : ""));
    c.titleColor = new Color(hex); c.subtitleColor = new Color("#cccccc"); c.titleFont = Font.boldMonospacedSystemFont(15); c.subtitleFont = Font.systemFont(12);
    rij.dismissOnSelect = false;
    rij.onSelect = async () => {
      const plek = await zoekPlek(m, fm);
      if (plek) {
        const e = 0.0035;
        await WebView.loadURL("https://www.openstreetmap.org/export/embed.html?bbox=" + [plek.lon - e * 1.6, plek.lat - e, plek.lon + e * 1.6, plek.lat + e].join(",") + "&layer=mapnik&marker=" + plek.lat + "," + plek.lon);
      } else {
        const a = new Alert(); a.title = DIENST[m.dienst].kort + " " + m.tijd + " " + plaatsNaam(m.plaats); a.message = (m.dienst === "ambu" ? "Bij ambulance staat geen kaartje.\n\n" : "Geen plek gevonden.\n\n") + omschrijving(m); a.addAction("OK"); await a.present();
      }
    };
    tabel.addRow(rij);
  }
  await tabel.present(false);
}


// ------------------------------------------------------------------ waarschuwing bij een nieuwe dringende melding
async function waarschuwNieuw(fm, lijst, nu, metA1) {
  const pad = fm.joinPath(fm.documentsDirectory(), "p2000-gemeld.json");
  const eerste = !fm.fileExists(pad);
  let gezien = []; try { if (!eerste) gezien = JSON.parse(fm.readString(pad)); } catch (e) { gezien = []; }
  const set = new Set(gezien), nieuw = [];
  for (const m of lijst) { const k = m.tijd + "|" + m.tekst; if (!set.has(k)) { set.add(k); nieuw.push(m); } }
  try { fm.writeString(pad, JSON.stringify([...set].slice(-300))); } catch (e) { /* bijzaak */ }
  if (eerste) return;  // eerste keer alles als gezien markeren
  for (const m of nieuw.reverse()) {
    const dringend = m.crit || m.grip || m.dienst === "mmt" || (metA1 && m.prio === "A1");
    if (!dringend || (m.wanneer && nu - m.wanneer.getTime() > 30 * 60000)) continue;
    try {
      const n = new Notification();
      n.title = DIENST[m.dienst].kort + (m.prio ? " " + m.prio : "") + " " + plaatsNaam(m.plaats);
      n.body = m.tijd + " " + omschrijving(m); n.sound = "alert"; n.openURL = URLScheme.forRunningScript();
      await n.schedule();
    } catch (e) { /* geen toestemming: stil overslaan */ }
  }
}
function spreekTekst(lijst, aantal, nu) {  // voor Siri/Opdrachten
  const LANG = { ambu: "ambulance", brw: "brandweer", pol: "politie", mmt: "Lifeliner", meld: "melding" };
  if (!lijst.length) return "Er zijn geen recente P2000 meldingen voor jouw plaatsen.";
  return lijst.slice(0, aantal).map((m) => LANG[m.dienst] + (m.prio ? " " + m.prio.split("").join(" ") : "") + " om " + m.tijd + " in " + plaatsNaam(m.plaats).toLowerCase() + ". " + omschrijving(m).toLowerCase() + ".").join(" ");
}

// ------------------------------------------------------------------ Scriptable (alleen op de iPhone)
// Seinpost-instellingen ophalen (zie start). Geeft "" als er niets is ingesteld.
async function leesSeinpost() {
  const topic = typeof WCFG_TOPIC !== "undefined" ? String(WCFG_TOPIC || "") : "";
  if (!/^[A-Za-z0-9_-]{16,40}$/.test(topic)) return "";
  const fm = FileManager.local(), pad = fm.joinPath(fm.documentsDirectory(), "p2000-seinpost.json");
  let c = {}; try { if (fm.fileExists(pad)) c = JSON.parse(fm.readString(pad)) || {}; } catch (e) { c = {}; }
  if (!c.gelezen || Date.now() - c.gelezen > 10 * 60 * 1000) {
    try {
      const req = new Request("https://ntfy.sh/" + topic + "-wcfg/json?poll=1&since=12h"); req.timeoutInterval = 8;
      const tekst = await req.loadString();
      let nieuw = null;
      for (const regel of tekst.split("\n")) {
        if (!regel.includes('"event":"message"')) continue;
        try { const o = JSON.parse(JSON.parse(regel).message); if (o && o.v === 1 && typeof o.p === "string" && (!nieuw || o.t >= nieuw.t)) nieuw = o; } catch (e) { /* overslaan */ }
      }
      c.gelezen = Date.now();
      if (nieuw && (!c.t || nieuw.t >= c.t)) { c.p = nieuw.p.slice(0, 400); c.t = nieuw.t; }
      fm.writeString(pad, JSON.stringify(c));
    } catch (e) { /* offline: de bewaarde instellingen blijven gelden */ }
  }
  return typeof c.p === "string" ? c.p : "";
}

const hexKleur = (k) => "#" + k.map((v) => ("0" + v.toString(16)).slice(-2)).join("");
async function start() {
  const inst = { ...INSTELLING };
  // Widget-parameter, delen gescheiden door ; : "mono" (wit-op-zwart voor het Helder/Getint-thema), een getal (2 = de
  // tweede nieuwste melding, handig in een widgetstapel om doorheen te vegen) en/of plaatsen, bijv. "2; mono; Den Bosch".
  let mono = false, idx = 0, alleOud = false, vlak = false, lijstModus = false, tekstModus = false, metA1 = false;
  const DK = ["ambu", "brw", "pol", "mmt"];
  // Instellingen uit Seinpost (versie 2): de webapp zet ze op ntfy.sh/<onderwerp>-wcfg; wij lezen ze hooguit elke 10 minuten
  // en bewaren ze op de telefoon (ntfy houdt berichten maar 12 uur). Alleen actief als WCFG_TOPIC bovenaan het script staat.
  let parameter = (args.widgetParameter || "").trim();
  try { const sp = await leesSeinpost(); if (sp) parameter = parameter ? parameter + "; " + sp : sp; } catch (e) { /* zonder Seinpost werkt de widget gewoon */ }
  if (parameter) {
    const delen = parameter.split(";").map((s) => s.trim());
    const laag = delen.map((s) => s.toLowerCase());
    if (laag.includes("mono")) mono = true;
    if (laag.includes("striping")) inst.striping = true;
    if (laag.includes("punten")) inst.punten = true;
    if (laag.includes("voertuigen")) inst.voertuigen = true;
    if (laag.includes("vlak")) vlak = true;  // hele widget in de kleur van de dienst, zwarte letters
    if (laag.includes("lijst")) lijstModus = true;  // overzicht van de laatste meldingen
    if (laag.includes("tekst")) tekstModus = true;  // vergrendelscherm als gewone tekst
    if (laag.includes("a1")) metA1 = true;  // ook waarschuwen bij A1
    if (laag.includes("oud")) alleOud = true;  // toon altijd de laatste melding, ook als die oud is
    const ds = laag.filter((s) => DK.includes(s)); if (ds.length) inst.diensten = ds;
    const getal = delen.find((s) => /^\d+$/.test(s)); if (getal) idx = Math.max(0, Math.min(19, +getal - 1));
    const pl = delen.filter((s) => s && !["mono", "oud", "striping", "punten", "voertuigen", "vlak", "lijst", "tekst", "a1", ...DK].includes(s.toLowerCase()) && !/^\d+$/.test(s)).join(",");
    if (pl) inst.plaatsen = pl.split(",").map((s) => s.trim()).filter(Boolean);
  }
  const fm = FileManager.local(), pad = fm.joinPath(fm.documentsDirectory(), "p2000-widget-cache.xml");
  let xml = null, fout = false;
  const geldig = (s) => s && (s.includes("<item>") || s.includes('class="DT"'));
  try {
    // Meerdere widgets (stapel) tegelijk: de feed hooguit eens per 60 seconden ophalen, de rest uit de gedeelde cache.
    const leeftijdCache = fm.fileExists(pad) ? Date.now() - fm.modificationDate(pad).getTime() : Infinity;
    if (leeftijdCache < 60000) { xml = fm.readString(pad); if (geldig(xml)) throw new Error("cache"); }
    xml = null;
    for (const url of [inst.feed, inst.reserve]) {  // hoofdbron, anders de reservebron
      try {
        const req = new Request(url); req.timeoutInterval = 15;
        const s = await req.loadString();
        if (geldig(s)) { xml = s; break; }
      } catch (e) { /* volgende bron */ }
    }
    if (!xml) throw new Error("geen feed");
    fm.writeString(pad, xml);
  } catch (e) { if (e.message !== "cache") { fout = true; xml = fm.fileExists(pad) ? fm.readString(pad) : null; } }
  const nu = Date.now();
  const nieuw = xml ? verwerk(xml, { ...inst, diensten: null }, 80) : [];
  // De feed houdt maar ~15 minuten bij; wij bewaren een week. Die geschiedenis is van alle widgets samen, dus opnieuw kijken wat bij deze plaatsen hoort.
  const alles = bewaarHistorie(fm, nieuw, nu).map((m) => beoordeel(m, inst)).filter(Boolean);
  const lijst = inst.diensten ? alles.filter((m) => inst.diensten.includes(m.dienst)) : alles;
  if (args.shortcutParameter !== undefined && args.shortcutParameter !== null) {  // Siri/Opdrachten: tekst teruggeven
    const aantal = Math.max(1, Math.min(5, parseInt(args.shortcutParameter, 10) || 1));
    Script.setShortcutOutput(spreekTekst(lijst, aantal, nu)); Script.complete(); return;
  }
  if (config.runsInWidget) await waarschuwNieuw(fm, lijst, nu, metA1);
  if (!config.runsInWidget) { await toonLijst(lijst, nu, fm); Script.complete(); return; }  // tik op de widget: scrollbare lijst
  const fam = config.widgetFamily || "";
  const recent = alleOud ? lijst : lijst.filter((m) => !m.wanneer || nu - m.wanneer.getTime() <= inst.recentMin * 60000);
  const m0 = recent[idx] || null;
  const rustTekst = !recent.length && lijst.length ? "LAATSTE: " + kortLeeftijd(lijst[0], nu) : "";
  const dagStart = new Date(nu); dagStart.setHours(0, 0, 0, 0);
  const vandaag = lijst.filter((m) => m.wanneer && m.wanneer.getTime() >= dagStart.getTime()).length;
  const telling = vandaag === 1 ? "1 MELDING VANDAAG" : (vandaag || "GEEN") + " MELDINGEN VANDAAG";
  const lockLed = fam === "accessoryRectangular" && !tekstModus;  // vergrendelscherm: ledscherm in wit
  if (lockLed) mono = true;
  if (vlak) inst.spoedBalk = false;
  const plek = fam === "large" && m0 && !lijstModus ? await zoekPlek(m0, fm) : null;  // kaartje alleen op groot, nooit bij ambulance
  const n = fam === "large" && !plek ? 2 : 1;
  const sc = lijstModus ? maakOverzicht(recent.slice(idx), n, nu) : maakScherm(recent.slice(idx, idx + n), n, nu, fout, inst, rustTekst, telling);
  let bg = [0, 0, 0];
  if (vlak && m0 && !lijstModus) {  // vlak thema: achtergrond in dienstkleur, alle letters zwart
    bg = DIENST[m0.dienst].kleur;
    for (let i = 0; i < sc.px.length; i++) { const k = sc.px[i]; if (k) sc.px[i] = k === GRIJS ? [70, 70, 70] : [0, 0, 0]; }
  } else if (mono) for (let i = 0; i < sc.px.length; i++) {  // iOS maakt het toch eenkleurig: kies zelf de helderheid
    const k = sc.px[i]; if (!k) continue;
    const g = Math.min(255, Math.round(255 * Math.pow((0.299 * k[0] + 0.587 * k[1] + 0.114 * k[2]) / 255, 0.6) * 1.1));
    sc.px[i] = [g, g, g];
  }
  const w = new ListWidget();
  w.url = URLScheme.forRunningScript();  // tik = scrollbare lijst met kaartje
  w.refreshAfterDate = new Date(nu + 60 * 1000);  // iOS beslist zelf; wij vragen elke minuut
  if (fam.startsWith("accessory") && !lockLed) {  // vergrendelscherm: gewone tekst (iOS maakt het zelf eenkleurig)
    const k1 = m0 ? DIENST[m0.dienst].kort + (m0.prio ? " " + m0.prio : "") + " " + m0.tijd : "P2000";
    if (fam === "accessoryInline") w.addText(m0 ? k1 + " " + plaatsNaam(m0.plaats) : "P2000: geen recente melding");
    else if (fam === "accessoryCircular") { const t = w.addText(m0 ? DIENST[m0.dienst].kort : "P2000"); t.font = Font.boldSystemFont(14); t.centerAlignText(); const t2 = w.addText(m0 ? m0.prio || m0.tijd : "-"); t2.font = Font.systemFont(12); t2.centerAlignText(); }
    else {
      const a = w.addText(m0 ? k1 : "P2000"); a.font = Font.boldSystemFont(13);
      const bb = w.addText(m0 ? plaatsNaam(m0.plaats) : fout ? "GEEN VERBINDING" : "GEEN RECENTE MELDING"); bb.font = Font.boldSystemFont(13);
      if (m0) { const c = w.addText(omschrijving(m0)); c.font = Font.systemFont(11); c.lineLimit = 2; }
    }
  } else {
    // Vol-formaat plaatje op exact de pixels van de widget: ledpunten in hele pixels, geen vervaging, zwarte achtergrond.
    const sch = Device.screenScale(), br = Device.screenSize().width;
    const MAAT = { 440: [170, 364, 382], 430: [170, 364, 382], 428: [170, 364, 382], 414: [169, 360, 376], 402: [158, 338, 354], 393: [158, 338, 354], 390: [158, 338, 354], 375: [155, 329, 345] };
    const t = MAAT[Math.round(br)] || MAAT[402];
    const pt = lockLed ? [172, 76] : fam === "small" ? [t[0], t[0]] : fam === "large" ? [t[1], t[2]] : [t[1], t[0]];
    const pw = Math.round(pt[0] * sch), ph = Math.round(pt[1] * sch);
    // Vul de hele widget: cellen net zo breed/hoog als nodig (alleen als dat niet te veel vervormt, anders gecentreerd)
    let cw = pw / 128, ch = (plek ? ph / 2 : ph) / sc.H;
    if (Math.max(cw, ch) / Math.min(cw, ch) > 1.2) cw = ch = Math.min(cw, ch);
    const ox = (pw - 128 * cw) / 2, oy = plek ? 0 : (ph - sc.H * ch) / 2;
    const dc = new DrawContext();
    dc.size = new Size(pw, ph); dc.opaque = true; dc.respectScreenScale = false;
    dc.setFillColor(new Color(hexKleur(bg))); dc.fillRect(new Rect(0, 0, pw, ph));
    const kaartY = Math.round(sc.H * ch) + 6;
    if (plek) {  // kaartje onder het ledscherm
      try { await tekenKaart(dc, plek, 0, kaartY, pw, ph - kaartY); } catch (e) { /* zonder kaartje verder */ }
      dc.setFillColor(new Color("#000000")); dc.fillRect(new Rect(0, 0, pw, kaartY));
    }
    for (let y = 0; y < sc.H; y++) for (let x = 0; x < 128; x++) {
      const k = sc.px[y * 128 + x]; if (!k) continue;
      dc.setFillColor(new Color(hexKleur(k)));
      const x0 = Math.round(ox + x * cw), x1 = Math.round(ox + (x + 1) * cw), y0 = Math.round(oy + y * ch), y1 = Math.round(oy + (y + 1) * ch);
      if (inst.punten) dc.fillEllipse(new Rect(x0 + (x1 - x0) * 0.04, y0 + (y1 - y0) * 0.04, (x1 - x0) * 0.92, (y1 - y0) * 0.92));
      else dc.fillRect(new Rect(x0, y0, x1 - x0, y1 - y0));  // dichte, niet-doorzichtige letters
    }
    w.backgroundColor = new Color(hexKleur(bg)); w.setPadding(0, 0, 0, 0);
    // Als gewone afbeelding (niet als achtergrond): in het Helder/Getint-thema van iOS verdwijnen achtergronden.
    const im = w.addImage(dc.getImage());
    im.imageSize = new Size(pt[0], pt[1]); im.centerAlignImage();
  }
  Script.setWidget(w);
  Script.complete();
}
async function startVeilig() {
  try { await start(); } catch (e) {  // laat de fout zien in plaats van een lege widget
    const w = new ListWidget(); w.backgroundColor = new Color("#000000");
    const t = w.addText("P2000 fout: " + e); t.textColor = new Color("#ff3030"); t.font = Font.systemFont(10);
    if (config.runsInWidget) Script.setWidget(w); else await w.presentMedium();
    Script.complete();
  }
}
if (typeof config !== "undefined" && typeof P2000_LOADER === "undefined") startVeilig();
if (typeof module !== "undefined") module.exports = { maakOverzicht, spoed, leesReserve, tekenVoertuig, kortLeeftijd, leesFeed, beoordeel, verwerk, maakScherm, INSTELLING, omschrijving };
