// Vrij.h - zelf plaatsen op het klokscherm (versie 5.80): waar de klok, de datum, het weer en de onderste regel staan en hoe
// groot ze zijn. De telefoon-app (vrijLees in index.html) rekent hetzelfde.
// Als tekst: "kx,ky,ks,dx,dy,ds,wx,wy,ws,wv,wr,ry" (leeg = uit). x = het midden, y = de bovenkant.
//   ks: klok 2, 3 of 4 keer zo groot; ds en ws: datum en weer 1 of 2; wv: weer als rij (0) of onder elkaar (1); wr: regenkans erbij.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include "Tijd.h"

#define VRIJ_LANG 56
struct Vrij { uint8_t aan, kx, ky, ks, dx, dy, ds, wx, wy, ws, wv, wr, ry; };

inline int vrijTussen(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
inline Vrij vrijLees(const char *s) {
  Vrij v = {0, 64, 3, 3, 64, 27, 1, 64, 39, 1, 0, 1, 52};
  int n[12];
  if (!s || siscanf(s, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", n, n + 1, n + 2, n + 3, n + 4, n + 5, n + 6, n + 7, n + 8, n + 9, n + 10, n + 11) != 12) return v;
  v.aan = 1;
  v.kx = vrijTussen(n[0], 0, 127); v.ky = vrijTussen(n[1], 0, 63); v.ks = vrijTussen(n[2], 2, 4);
  v.dx = vrijTussen(n[3], 0, 127); v.dy = vrijTussen(n[4], 0, 63); v.ds = vrijTussen(n[5], 1, 2);
  v.wx = vrijTussen(n[6], 0, 127); v.wy = vrijTussen(n[7], 0, 63); v.ws = vrijTussen(n[8], 1, 2);
  v.wv = vrijTussen(n[9], 0, 1); v.wr = vrijTussen(n[10], 0, 1); v.ry = vrijTussen(n[11], 0, 57);
  return v;
}
// linkerkant van een stuk van breedte w met zijn midden op cx; het blijft altijd helemaal in beeld
inline int vrijX(int cx, int w) { return vrijTussen(cx - w / 2, 0, w < 128 ? 128 - w : 0); }
inline int vrijY(int y, int h) { return vrijTussen(y, 0, h < 64 ? 64 - h : 0); }
