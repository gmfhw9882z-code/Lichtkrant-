#!/usr/bin/env python3
"""Bron van de pixel-emoji (7x7). Maakt de C-tabel voor Emoji.h en de JS-tabel voor de app,
en een PNG om ze te bekijken."""
import sys, json

PALET = {
    "R": (230, 25, 35), "r": (150, 0, 15), "O": (255, 120, 0), "Y": (255, 200, 0), "N": (150, 75, 20),
    "G": (40, 200, 50), "g": (0, 120, 30), "B": (40, 100, 255), "b": (110, 190, 255), "W": (235, 235, 235),
    "S": (140, 140, 155), "P": (255, 100, 180), "V": (170, 70, 255),
}

# (naam, code points: de eerste is de 'echte', de rest wordt ook herkend), 7 regels van 7
EMOJI = [
    ("hart", [0x2764, 0x1F9E1, 0x1F49B, 0x1F49A, 0x1F499, 0x1F49C, 0x1F496, 0x1F497, 0x1F493, 0x1F495, 0x2763, 0x1F49E, 0x1F498, 0x1F49D],
     [".RR.RR.", "RRRRRRR", "RRRRRRR", "RRRRRRR", ".RRRRR.", "..RRR..", "...R..."]),
    ("lach", [0x1F600, 0x1F603, 0x1F604, 0x1F601, 0x1F642, 0x1F60A, 0x263A],
     [".YYYYY.", "YYYYYYY", "YY.Y.YY", "YYYYYYY", "Y.YYY.Y", "YY...YY", ".YYYYY."]),
    ("lachtranen", [0x1F602, 0x1F923],
     [".YYYYY.", "YYYYYYY", "Y..Y..Y", "bYYYYYb", "b.....b", "YY...YY", ".YYYYY."]),
    ("verliefd", [0x1F60D, 0x1F970, 0x1F618],
     [".YYYYY.", "RYRYRYR", "RRRYRRR", "YRYYYRY", "Y.YYY.Y", "YY...YY", ".YYYYY."]),
    ("cool", [0x1F60E],
     [".YYYYY.", "YYYYYYY", "BBBBBBB", "YBBYBBY", "Y.YYY.Y", "YY...YY", ".YYYYY."]),
    ("verdrietig", [0x1F622, 0x1F62D, 0x1F625, 0x1F61E, 0x2639, 0x1F641],
     [".YYYYY.", "YYYYYYY", "YY.Y.YY", "YbYYYYY", "Yb...YY", "Y.YYY.Y", ".YYYYY."]),
    ("boos", [0x1F621, 0x1F620, 0x1F92C],
     [".RRRRR.", "R.RRR.R", "RR.R.RR", "RRRRRRR", "RR...RR", "R.RRR.R", ".RRRRR."]),
    ("verbaasd", [0x1F62E, 0x1F632, 0x1F631, 0x1F62F],
     [".YYYYY.", "YYYYYYY", "Y.YYY.Y", "YYYYYYY", "YY...YY", "YY...YY", ".YYYYY."]),
    ("knipoog", [0x1F609, 0x1F61C],
     [".YYYYY.", "YYYYYYY", "YY.Y..Y", "YYYYYYY", "Y.YYY.Y", "YY...YY", ".YYYYY."]),
    ("duim", [0x1F44D],
     ["..Y....", "..YY...", ".YYY...", "BYYYYYY", "BYYYYY.", "BYYYYYY", "BYYYYY."]),
    ("feest", [0x1F389, 0x1F38A, 0x1F973],
     [".P..V.Y", "...Y...", "Y.G..B.", "..OO..P", ".OOO...", "OOO.G..", "OO....."]),
    ("taart", [0x1F382, 0x1F370, 0x1F9C1],
     [".Y.Y.Y.", ".W.W.W.", "PPPPPPP", "WPWPWPW", "NNNNNNN", "NNNNNNN", "SSSSSSS"]),
    ("cadeau", [0x1F381],
     [".R...R.", "..R.R..", "BBBRBBB", "BBBRBBB", "RRRRRRR", "BBBRBBB", "BBBRBBB"]),
    ("kerstboom", [0x1F384],
     ["...Y...", "..GGG..", ".GRGGG.", "..GGG..", ".GGGBG.", "GGYGGGG", "...N..."]),
    ("ster", [0x2B50, 0x1F31F, 0x2728],
     ["...Y...", "...Y...", "YYYYYYY", ".YYYYY.", "..YYY..", ".YY.YY.", ".Y...Y."]),
    ("zon", [0x2600, 0x1F31E],
     ["Y..Y..Y", ".Y...Y.", "..OOO..", "YYOOOYY", "..OOO..", ".Y...Y.", "Y..Y..Y"]),
    ("regen", [0x1F327, 0x1F326, 0x2614],
     ["..SSS..", ".SSSSS.", "SSSSSSS", ".SSSSS.", ".B..B..", "B..B..B", "..B..B."]),
    ("sneeuwvlok", [0x2744, 0x1F328],
     ["...b...", ".b.b.b.", "..bbb..", "bbbWbbb", "..bbb..", ".b.b.b.", "...b..."]),
    ("bliksem", [0x26A1, 0x26C8, 0x1F329],
     ["....YY.", "...YY..", "..YY...", ".YYYYY.", "...YY..", "..YY...", ".YY...."]),
    ("vuur", [0x1F525],
     ["...R...", "..RR...", "..ROR.R", ".RROORR", "RROYYOR", "ROYYYOR", ".ROYOR."]),
    ("ambulance", [0x1F691],
     [".B.R...", "YYYYYY.", "YYRYYbY", "YRRRYbY", "YYRYYYY", "YYYYYYY", ".S...S."]),
    ("brandweer", [0x1F692],
     ["SSSSSB.", "RRRRRR.", "RRRRRbb", "RRRRRbR", "WWWWWWW", "RRRRRRR", ".S...S."]),
    ("politie", [0x1F693, 0x1F694, 0x1F6A8],
     ["..BR...", ".WWWWW.", ".WbWbW.", "WWWWWWW", "BBBBRRR", "WWWWWWW", ".S...S."]),
    ("helikopter", [0x1F681],
     ["SSSSSSS", "...S...", "..YYYY.", "Y.YYbbY", "YYYYYYY", "..YYYY.", ".SSSSS."]),
    ("bel", [0x1F514],
     ["...Y...", "..YYY..", ".YYYYY.", ".YYYYY.", ".YYYYY.", "YYYYYYY", "...O..."]),
    ("sneeuwpop", [0x26C4, 0x2603],
     ["..SSS..", ".SSSSS.", "..WOW..", "..WWW..", ".WWWWW.", "WWWWWWW", ".WWWWW."]),
    ("pizza", [0x1F355],
     ["NNNNNNN", "YRYYYRY", ".YYYRY.", ".YRYYY.", "..YRY..", "...Y...", "......."]),
    ("voetbal", [0x26BD],
     [".WW.WW.", "WWWWWWW", "WW...WW", ".W...W.", "WWW.WWW", "WWWWWWW", ".WW.WW."]),
    ("hond", [0x1F436, 0x1F415],
     ["NN...NN", "NWWWWWN", "NW.W.WN", ".WWWWW.", ".WW.WW.", "..WPW..", "...P..."]),
    ("muziek", [0x1F3B5, 0x1F3B6],
     ["..VVVVV", "..V...V", "..V...V", "..V...V", "VVV.VVV", "VVV.VVV", "......."]),
    ("maan", [0x1F319, 0x1F31B, 0x1F31C],
     ["..YYY..", ".YY....", "YY.....", "YY.....", "YY.....", ".YY....", "..YYY.."]),
    ("regenboog", [0x1F308],
     ["..RRR..", ".ROOOR.", "ROYYYOR", "OYG.GYO", "YGB.BGY", "GB...BG", "B.....B"]),
    ("drol", [0x1F4A9],
     ["...N...", "..NNN..", ".NNNNN.", ".NWNWN.", "NNNNNNN", "NNNNNNN", "NNNNNNN"]),
    ("aubergine", [0x1F346],
     ["....GG.", "...GVV.", "..VVVV.", ".VVVVV.", "VVVVV..", "VVVV...", ".VV...."]),
    ("piemel", [0x2970],  # tekst "\u03b5\u2970" (epsilon + pijl): de epsilon wordt weggelaten, zie utf8NaarIntern
     [".......", "PP.....", "PPPPPPR", "PPPPPPR", "PP.....", ".......", "......."]),
]
assert len(EMOJI) <= 128  # intern 0x80 + nummer
for n, cps, spr in EMOJI:
    assert len(spr) == 7 and all(len(r) == 7 for r in spr), n
    assert all(ch == "." or ch in PALET for r in spr for ch in r), n
alle = [cp for _, cps, _ in EMOJI for cp in cps]
assert len(alle) == len(set(alle))


def c_tabel():
    o = ["// ---- gemaakt door emoji_bron.py, niet met de hand aanpassen ----",
         "#define EMOJI_AANTAL %d" % len(EMOJI),
         "// kleuren: letter, r, g, b",
         "const char EMOJI_LETTERS[] = \"%s\";" % "".join(PALET),
         "const uint8_t EMOJI_RGB[][3] = {%s};" % ", ".join("{%d, %d, %d}" % PALET[k] for k in PALET),
         "const char *const EMOJI_SPR[EMOJI_AANTAL][7] = {"]
    for n, cps, spr in EMOJI:
        o.append("    {%s},  // %s" % (", ".join('"%s"' % r for r in spr), n))
    o.append("};")
    o.append("// unicode -> nummer (de eerste per emoji is de 'echte', die gaat ook terug naar de telefoon)")
    o.append("const uint32_t EMOJI_ECHT[EMOJI_AANTAL] = {%s};" % ", ".join("0x%X" % cps[0] for _, cps, _ in EMOJI))
    paren = sorted((cp, i) for i, (_, cps, _) in enumerate(EMOJI) for cp in cps)
    o.append("const uint32_t EMOJI_CP[] = {%s};" % ", ".join("0x%X" % cp for cp, _ in paren))
    o.append("const uint8_t EMOJI_NR[] = {%s};" % ", ".join(str(i) for _, i in paren))
    o.append("// ---- einde gemaakte tabel ----")
    return "\n".join(o)


def js_tabel():
    d = {"pal": {k: "#%02x%02x%02x" % v for k, v in PALET.items()},
         "e": [[n, [chr(c) for c in cps], spr] for n, cps, spr in EMOJI]}
    return "const EMOJI=" + json.dumps(d, ensure_ascii=False, separators=(",", ":")) + ";"


if __name__ == "__main__":
    wat = sys.argv[1]
    if wat == "c": print(c_tabel())
    elif wat == "js": print(js_tabel())
    elif wat == "png":
        from PIL import Image, ImageDraw
        s = 14
        im = Image.new("RGB", (8 * 9 * s, 5 * 9 * s), (8, 8, 10))
        dr = ImageDraw.Draw(im)
        for i, (n, cps, spr) in enumerate(EMOJI):
            ox, oy = (i % 8) * 9 * s + s, (i // 8) * 9 * s + s
            for y in range(7):
                for x in range(7):
                    ch = spr[y][x]
                    k = PALET[ch] if ch != "." else (25, 25, 30)
                    dr.ellipse([ox + x * s + 1, oy + y * s + 1, ox + x * s + s - 2, oy + y * s + s - 2], fill=k)
        im.save(sys.argv[2])
