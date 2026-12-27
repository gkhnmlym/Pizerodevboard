// KOVBOY ARCADE - oyunlar
// Bu dosya hem kartta (Arduino) hem de tarayici simulasyonunda calisir.
// Simulasyon, "node firmware/simulasyon/derle.mjs" ile bu dosyadan uretilir.
// Bu yuzden sade yazildi:
//  - tam sayi bolmesi icin idiv(a,b), tam sayiya cevirmek icin toInt(x)
//  - her degiskene baslangic degeri verilir, diziler tek boyutludur
#pragma once
namespace ka {

// ---------------------------------------------------------------- GIRISLER
static int joyX = 0, joyY = 0;            // -100..100 (sag +, asagi +)
static int tiltX = 0, tiltY = 0;          // -100..100 (sag +, asagi +)
static bool hasMpu = false;
static bool tiltZero = false;             // oyun istedi: su anki tutusu duz say
static bool btnA = false, btnB = false, btnS = false, btnJ = false;
// ---------------------------------------------------------------- CIKISLAR
static uint8_t fb[1024];                  // SSD1306 sayfa duzeni
static bool ledR = false, ledG = false;
static int sndFreq = 0;                   // 0 = sessiz
static int hi[16];

// ---------------------------------------------------------------- KENARLAR
static bool oA = false, oB = false, oS = false, oJ = false;
static bool pA = false, pB = false, pS = false, pJ = false;
static bool pL = false, pR = false, pU = false, pD = false;
static int oDir = 0;
static int tk = 0;                        // kare sayaci (30 kare/sn)

static int mini(int a, int b) { return a < b ? a : b; }
static int maxi(int a, int b) { return a > b ? a : b; }
static int absi(int a) { return a < 0 ? -a : a; }
static float absf(float a) { return a < 0 ? -a : a; }
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

static int jDir = 0;
static int joyDir() { return jDir; }      // 0 yok 1 yukari 2 sag 3 asagi 4 sol
static void readDir() {                   // esikte titreme cift adim yapmasin
  int ax = absi(joyX), ay = absi(joyY);
  int lim = jDir == 0 ? 45 : 28;
  if (ax < lim && ay < lim) { jDir = 0; return; }
  if (jDir == 2 || jDir == 4) ax += 12;
  if (jDir == 1 || jDir == 3) ay += 12;
  if (ax > ay) jDir = joyX > 0 ? 2 : 4;
  else jDir = joyY > 0 ? 3 : 1;
}
static int steerX() { return hasMpu ? tiltX : joyX; }
static int steerY() { return hasMpu ? tiltY : joyY; }

static void readEdges() {
  pA = btnA && !oA; pB = btnB && !oB; pS = btnS && !oS; pJ = btnJ && !oJ;
  oA = btnA; oB = btnB; oS = btnS; oJ = btnJ;
  readDir();
  int d = jDir;
  pU = d == 1 && oDir != 1; pR = d == 2 && oDir != 2;
  pD = d == 3 && oDir != 3; pL = d == 4 && oDir != 4;
  oDir = d;
}

// ---------------------------------------------------------------- SES
static int nF[24];
static int nD[24];
static int nHead = 0, nTail = 0, nLeft = 0;
static void note(int f, int ms) {
  int n = (nTail + 1) % 24;
  if (n == nHead) return;
  nF[nTail] = f; nD[nTail] = ms; nTail = n;
}
static void sfx(int f, int ms) { nHead = nTail; nLeft = 0; note(f, ms); }
static void soundTick() {
  if (nLeft > 0) nLeft -= 33;
  if (nLeft <= 0) {
    if (nHead == nTail) { sndFreq = 0; nLeft = 0; }
    else { sndFreq = nF[nHead]; nLeft = nD[nHead]; nHead = (nHead + 1) % 24; }
  }
}
static void songWin() { sfx(784, 90); note(1047, 90); note(1319, 90); note(1568, 200); }
static void songLose() { sfx(660, 130); note(523, 130); note(415, 130); note(330, 300); }
static void songIntro() {
  sfx(880, 90); note(1175, 90); note(880, 90); note(1175, 90); note(880, 350);
  note(698, 250); note(784, 250); note(587, 500);
}

// ---------------------------------------------------------------- CIZIM
static const uint8_t FONT[] = {
  0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x5F,0x00,0x00, 0x00,0x07,0x00,0x07,0x00, 0x14,0x7F,0x14,0x7F,0x14,
  0x24,0x2A,0x7F,0x2A,0x12, 0x23,0x13,0x08,0x64,0x62, 0x36,0x49,0x56,0x20,0x50, 0x00,0x08,0x07,0x03,0x00,
  0x00,0x1C,0x22,0x41,0x00, 0x00,0x41,0x22,0x1C,0x00, 0x2A,0x1C,0x7F,0x1C,0x2A, 0x08,0x08,0x3E,0x08,0x08,
  0x00,0x80,0x70,0x30,0x00, 0x08,0x08,0x08,0x08,0x08, 0x00,0x00,0x60,0x60,0x00, 0x20,0x10,0x08,0x04,0x02,
  0x3E,0x51,0x49,0x45,0x3E, 0x00,0x42,0x7F,0x40,0x00, 0x72,0x49,0x49,0x49,0x46, 0x21,0x41,0x49,0x4D,0x33,
  0x18,0x14,0x12,0x7F,0x10, 0x27,0x45,0x45,0x45,0x39, 0x3C,0x4A,0x49,0x49,0x31, 0x41,0x21,0x11,0x09,0x07,
  0x36,0x49,0x49,0x49,0x36, 0x46,0x49,0x49,0x29,0x1E, 0x00,0x00,0x14,0x00,0x00, 0x00,0x40,0x34,0x00,0x00,
  0x00,0x08,0x14,0x22,0x41, 0x14,0x14,0x14,0x14,0x14, 0x00,0x41,0x22,0x14,0x08, 0x02,0x01,0x59,0x09,0x06,
  0x3E,0x41,0x5D,0x59,0x4E, 0x7C,0x12,0x11,0x12,0x7C, 0x7F,0x49,0x49,0x49,0x36, 0x3E,0x41,0x41,0x41,0x22,
  0x7F,0x41,0x41,0x41,0x3E, 0x7F,0x49,0x49,0x49,0x41, 0x7F,0x09,0x09,0x09,0x01, 0x3E,0x41,0x41,0x51,0x73,
  0x7F,0x08,0x08,0x08,0x7F, 0x00,0x41,0x7F,0x41,0x00, 0x20,0x40,0x41,0x3F,0x01, 0x7F,0x08,0x14,0x22,0x41,
  0x7F,0x40,0x40,0x40,0x40, 0x7F,0x02,0x1C,0x02,0x7F, 0x7F,0x04,0x08,0x10,0x7F, 0x3E,0x41,0x41,0x41,0x3E,
  0x7F,0x09,0x09,0x09,0x06, 0x3E,0x41,0x51,0x21,0x5E, 0x7F,0x09,0x19,0x29,0x46, 0x26,0x49,0x49,0x49,0x32,
  0x03,0x01,0x7F,0x01,0x03, 0x3F,0x40,0x40,0x40,0x3F, 0x1F,0x20,0x40,0x20,0x1F, 0x3F,0x40,0x38,0x40,0x3F,
  0x63,0x14,0x08,0x14,0x63, 0x03,0x04,0x78,0x04,0x03, 0x61,0x59,0x49,0x4D,0x43
};

static void cls() { for (int i = 0; i < 1024; i++) fb[i] = 0; }
// c: 0 siyah, 1 beyaz, 2 ters cevir
static void px(int x, int y, int c) {
  if (x < 0 || y < 0 || x > 127 || y > 63) return;
  int i = (y >> 3) * 128 + x;
  int m = 1 << (y & 7);
  if (c == 1) fb[i] = fb[i] | m;
  else if (c == 0) fb[i] = fb[i] & (255 - m);
  else fb[i] = fb[i] ^ m;
}
static void box(int x, int y, int w, int h, int c) {
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c);
}
static void frame(int x, int y, int w, int h, int c) {
  box(x, y, w, 1, c); box(x, y + h - 1, w, 1, c);
  box(x, y + 1, 1, h - 2, c); box(x + w - 1, y + 1, 1, h - 2, c);
}
static void line(int xa, int ya, int xb, int yb, int c) {
  int n = maxi(absi(xb - xa), absi(yb - ya));
  if (n == 0) { px(xa, ya, c); return; }
  for (int i = 0; i <= n; i++) px(xa + idiv((xb - xa) * i, n), ya + idiv((yb - ya) * i, n), c);
}
static void disc(int cx, int cy, int r, int c) {
  for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++)
    if (i * i + j * j <= r * r + 1) px(cx + i, cy + j, c);
}
static void ring(int cx, int cy, int r, int c) {
  for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
    int d = i * i + j * j;
    if (d <= r * r + 1 && d > (r - 1) * (r - 1) + 1) px(cx + i, cy + j, c);
  }
}
static int slen(const char* s) { int n = 0; while (chr(s, n) != 0) n++; return n; }
static void glyph(int x, int y, int ch, int sc, int c) {
  if (ch > 96 && ch < 123) ch -= 32;
  if (ch < 32 || ch > 90) return;
  for (int i = 0; i < 5; i++) {
    int b = FONT[(ch - 32) * 5 + i];
    for (int j = 0; j < 8; j++) if ((b >> j) & 1) box(x + i * sc, y + j * sc, sc, sc, c);
  }
}
static void text(int x, int y, const char* s, int sc, int c) {
  for (int i = 0; chr(s, i) != 0; i++) glyph(x + i * 6 * sc, y, chr(s, i), sc, c);
}
static void ctext(int y, const char* s, int sc) { text(64 - slen(s) * 3 * sc, y, s, sc, 1); }
static int numw(int v) { int n = 1; while (v > 9) { v = idiv(v, 10); n++; } return n * 6; }
static void num(int x, int y, int v, int sc, int c) {
  if (v < 0) v = 0;
  int n = idiv(numw(v), 6);
  for (int i = n - 1; i >= 0; i--) { glyph(x + i * 6 * sc, y, 48 + v % 10, sc, c); v = idiv(v, 10); }
}
// '#' beyaz, 'o' siyah, '.' saydam
static void spr(int x, int y, int w, const char* s, bool flip) {
  for (int i = 0; chr(s, i) != 0; i++) {
    int c = chr(s, i);
    int cx = i % w;
    if (flip) cx = w - 1 - cx;
    if (c == 35) px(x + cx, y + idiv(i, w), 1);
    else if (c == 111) px(x + cx, y + idiv(i, w), 0);
  }
}

static const char* S_COWBOY =
  "...####..."
  "...####..."
  "##########"
  "..#o##o#.."
  "..######.."
  "...####..."
  ".########."
  "##.####.##"
  "#..####.##"
  "...####..#"
  "...####..."
  "...#..#..."
  "...#..#..."
  "..##..##..";
static const char* S_SHOOT =
  "...####......."
  "...####......."
  "##########...."
  "..#o##o#......"
  "..######......"
  "...####...####"
  ".###########.."
  "##.####......."
  "#..####......."
  "...####......."
  "...####......."
  "...#..#......."
  "...#..#......."
  "..##..##......";
static const char* S_DEAD =
  "..............##"
  "..#..........###"
  "..#..######.#.##"
  "################"
  "############.###"
  ".............###"
  "..............##";
static const char* S_CACTUS =
  "...##..."
  "...##..#"
  "#..##..#"
  "#..##..#"
  "#..##.##"
  "##.####."
  ".####..."
  "...##..."
  "...##..."
  "...##..."
  "...##..."
  "...##...";
static const char* S_VULT1 =
  "#.......#.."
  "##.....##.."
  ".##...##..."
  "..#######.."
  "...#####o##"
  "....###..#."
  "...#......."
;
static const char* S_VULT2 =
  "..........."
  "..........."
  "..#######.."
  ".########.."
  "###.####o##"
  "#...###..#."
  "...#.......";
static const char* S_HORSE1 =
  "......###......"
  ".....#####....."
  "......##...##.."
  "......###.####."
  "#.....##.######"
  ".#############."
  "..##########..."
  "..#########...."
  "..##....###...."
  ".##......##...."
  ".#........##..."
  "#..........#...";
static const char* S_HORSE2 =
  "......###......"
  ".....#####....."
  "......##...##.."
  "......###.####."
  ".#....##.######"
  "#.############."
  "..##########..."
  "..#########...."
  "...##..###....."
  "....#..#......."
  "...##.##......."
  "...#..#........";
static const char* S_BULL =
  ".#..#..................."
  ".####..................."
  "######.....###########.."
  "#o####################.#"
  "######################.#"
  ".####################..#"
  "...##################..."
  "...##################..."
  "...###...........####..."
  "...##.............###..."
  "..##...............##..."
  "..#.................##..";
static const char* S_MAN8 =
  "..####.."
  "########"
  ".#o##o#."
  ".######."
  "..####.."
  ".######."
  "..#..#.."
  ".##..##.";
static const char* S_BAD8 =
  ".######."
  "########"
  ".o#oo#o."
  "..####.."
  ".oooooo."
  "########"
  "#.####.#"
  ".##..##.";
static const char* S_STAR =
  "...#..."
  "...#..."
  "#######"
  ".#####."
  "..###.."
  ".##.##."
  ".#...#.";

// ---------------------------------------------------------------- ORTAK
static int score = 0, lives = 3, level = 1;
static bool over = false;
static int wait = 0;                      // oyun ici bekleme

static void hud() {
  num(0, 0, score, 1, 1);
  for (int i = 0; i < lives; i++) spr(121 - i * 8, 0, 7, S_STAR, false);
}
static void loseLife() {
  lives--;
  if (lives <= 0) over = true;
}
static void hurt() { sfx(300, 100); note(200, 200); }
static void good() { sfx(1568, 40); note(2093, 60); }

// ================================================================ 1 DUELLO
static int dSt = 0, dT = 0, dLim = 0, dMs = 0, dRes = 0;
static void duelRound() { dSt = 0; dT = 0; dRes = 0; }
static void duelInit() { duelRound(); }
static void duelTick() {
  dT++;
  int lx = 34, rx = 84;
  if (dSt == 0) {                         // iki silahsor uzaklasir
    int w = mini(dT, 30);
    lx = 54 - idiv(w * 20, 30); rx = 64 + idiv(w * 20, 30);
    if (dT % 10 == 1) sfx(220, 40);
    if (dT > 34) { dSt = 1; dT = 0; dLim = 30 + rnd(100); }
  } else if (dSt == 1) {
    ledR = true;
    if (pA) { dRes = 3; dSt = 3; dT = 0; hurt(); loseLife(); }
    else if (dT >= dLim) { dSt = 2; dT = 0; sfx(2600, 120); }
  } else if (dSt == 2) {
    ledG = true;
    int en = maxi(8, 22 - score);
    if (pA) { dMs = dT * 33; dRes = 1; dSt = 3; dT = 0; score++; sfx(180, 60); note(1568, 80); note(2093, 120); }
    else if (dT >= en) { dRes = 2; dSt = 3; dT = 0; hurt(); loseLife(); }
  } else if (dT > 50 && !over) duelRound();
  hud();
  line(0, 58, 127, 58, 1);
  for (int i = 0; i < 128; i += 9) px(i, 61, 1);
  disc(64, 20, 5, 1);
  spr(8, 46, 8, S_CACTUS, false); spr(112, 46, 8, S_CACTUS, true);
  if (dRes == 2) spr(lx - 4, 51, 16, S_DEAD, false);
  else if (dRes == 1) spr(lx, 44, 14, S_SHOOT, false);
  else spr(lx, 44, 10, S_COWBOY, false);
  if (dRes == 1) spr(rx - 4, 51, 16, S_DEAD, true);
  else if (dRes == 2) spr(rx - 4, 44, 14, S_SHOOT, true);
  else spr(rx, 44, 10, S_COWBOY, true);
  if (dSt == 1) ctext(30, "BEKLE...", 1);
  if (dSt == 2) { box(34, 24, 60, 18, 0); ctext(26, "VUR!", 2); }
  if (dRes == 1) { ctext(10, "KAZANDIN", 1); num(48, 30, dMs, 1, 1); text(50 + numw(dMs), 30, "MS", 1, 1); }
  if (dRes == 2) ctext(30, "GEC KALDIN", 1);
  if (dRes == 3) ctext(30, "ERKEN CEKTIN!", 1);
}

// ================================================================ 2 DINAMITCI
// harita: 0 bos 1 kaya 2 sandik 3 fitil(menzil) 4 ek dinamit
static uint8_t bm[105];
static uint8_t bFire[105];
static int bBomb[105];                    // kalan fitil karesi
static int bx = 0, by = 0, bdx = 0, bdy = 0, bMax = 1, bRange = 1, bSafe = 0;
static int ex[8];
static int ey[8];
static int ed[8];
static bool ea[8];
static int DX[5] = {0, 0, 1, 0, -1};
static int DY[5] = {0, -1, 0, 1, 0};
static bool bFree(int cx, int cy) {
  if (cx < 0 || cy < 0 || cx > 14 || cy > 6) return false;
  int i = cy * 15 + cx;
  return bm[i] != 1 && bm[i] != 2 && bBomb[i] == 0;
}
static void bombHome() { bx = 0; by = 0; bdx = 0; bdy = 0; bSafe = 60; }
static void bombLevel() {
  for (int i = 0; i < 105; i++) {
    int cx = i % 15, cy = idiv(i, 15);
    bFire[i] = 0; bBomb[i] = 0; bm[i] = 0;
    if (cx % 2 == 1 && cy % 2 == 1) bm[i] = 1;
    else if (cx + cy > 2 && rnd(100) < 38) bm[i] = 2;
  }
  int n = mini(8, 2 + level);
  for (int i = 0; i < 8; i++) {
    ea[i] = i < n; ed[i] = 0;
    int cx = 6 + 2 * rnd(5), cy = 2 * rnd(4);
    ex[i] = cx * 8; ey[i] = cy * 8;
    bm[cy * 15 + cx] = 0;
    if (cx < 14) bm[cy * 15 + cx + 1] = 0;
  }
  bombHome();
}
static void bombInit() { bMax = 1; bRange = 2; bombLevel(); }
static bool burn(int cx, int cy) {        // true: alev devam eder
  if (cx < 0 || cy < 0 || cx > 14 || cy > 6) return false;
  int i = cy * 15 + cx;
  if (bm[i] == 1) return false;
  bFire[i] = 12;
  if (bBomb[i] > 1) bBomb[i] = 1;         // zincirleme
  if (bm[i] == 2) {
    int r = rnd(100);
    bm[i] = r < 12 ? 3 : (r < 24 ? 4 : 0);
    score += 1;
    return false;
  }
  return true;
}
static void bombTick() {
  if (bSafe > 0) bSafe--;
  if (bx % 8 == 0 && by % 8 == 0) {       // hucrede: yon sec
    int d = joyDir();
    int cx = idiv(bx, 8), cy = idiv(by, 8);
    bdx = 0; bdy = 0;
    if (d > 0 && bFree(cx + DX[d], cy + DY[d])) { bdx = DX[d]; bdy = DY[d]; }
    int i = cy * 15 + cx;
    if (bm[i] == 3) { bm[i] = 0; bRange = mini(5, bRange + 1); good(); }
    if (bm[i] == 4) { bm[i] = 0; bMax = mini(4, bMax + 1); good(); }
  }
  bx += bdx; by += bdy;
  int pc = idiv(by + 4, 8) * 15 + idiv(bx + 4, 8);
  if (pA) {
    int n = 0;
    for (int i = 0; i < 105; i++) if (bBomb[i] > 0) n++;
    if (n < bMax && bBomb[pc] == 0) { bBomb[pc] = 66; sfx(400, 40); }
  }
  for (int i = 0; i < 105; i++) {
    if (bFire[i] > 0) bFire[i] = bFire[i] - 1;
    if (bBomb[i] > 0) {
      bBomb[i] = bBomb[i] - 1;
      if (bBomb[i] == 0) {
        int cx = i % 15, cy = idiv(i, 15);
        burn(cx, cy);
        for (int d = 1; d < 5; d++)
          for (int k = 1; k <= bRange; k++) if (!burn(cx + DX[d] * k, cy + DY[d] * k)) break;
        sfx(160, 90); note(110, 120);
      }
    }
    if (bFire[i] > 8) ledR = true;
  }
  bool hit = bFire[pc] > 0;
  int alive = 0;
  for (int e = 0; e < 8; e++) {
    if (!ea[e]) continue;
    alive++;
    if (tk % 2 == 0) {
      if (ex[e] % 8 == 0 && ey[e] % 8 == 0) {
        int cx = idiv(ex[e], 8), cy = idiv(ey[e], 8);
        if (ed[e] == 0 || rnd(4) == 0 || !bFree(cx + DX[ed[e]], cy + DY[ed[e]])) {
          ed[e] = 0;
          int s = rnd(4);
          for (int k = 0; k < 4; k++) {
            int d = 1 + (s + k) % 4;
            if (bFree(cx + DX[d], cy + DY[d])) { ed[e] = d; break; }
          }
        }
      }
      ex[e] = ex[e] + DX[ed[e]]; ey[e] = ey[e] + DY[ed[e]];
    }
    int ec = idiv(ey[e] + 4, 8) * 15 + idiv(ex[e] + 4, 8);
    if (bFire[ec] > 0) { ea[e] = false; score += 10; note(1800, 60); continue; }
    if (absi(ex[e] - bx) < 6 && absi(ey[e] - by) < 6) hit = true;
  }
  if (hit && bSafe == 0) { hurt(); loseLife(); bombHome(); }
  if (alive == 0) { level++; score += 20; songWin(); bombLevel(); }

  hud();
  text(48, 0, "B", 1, 1); num(54, 0, level, 1, 1);
  for (int i = 0; i < 105; i++) {
    int x = 4 + (i % 15) * 8, y = 8 + idiv(i, 15) * 8;
    if (bm[i] == 1) { box(x + 1, y, 6, 8, 1); box(x, y + 1, 8, 6, 1); px(x + 2, y + 3, 0); px(x + 5, y + 5, 0); }
    if (bm[i] == 2) { frame(x, y, 8, 8, 1); line(x + 1, y + 1, x + 6, y + 6, 1); }
    if (bm[i] == 3) glyph(x + 1, y, 42, 1, 1);
    if (bm[i] == 4) glyph(x + 1, y, 43, 1, 1);
    if (bBomb[i] > 0) { box(x + 2, y + 2, 4, 6, 1); if (tk % 4 < 2) px(x + 5, y, 1); px(x + 4, y + 1, 1); }
    if (bFire[i] > 0) { for (int k = 0; k < 8; k++) for (int j = 0; j < 8; j++) if ((k + j + tk) % 2 == 0) px(x + k, y + j, 1); }
  }
  for (int e = 0; e < 8; e++) if (ea[e]) spr(4 + ex[e], 8 + ey[e], 8, S_BAD8, false);
  if (bSafe == 0 || tk % 4 < 2) spr(4 + bx, 8 + by, 8, S_MAN8, false);
}

// ================================================================ 3 UCAN AKBABA
static float fY = 30, fV = 0;
static float fX[3];
static int fG[3];
static bool fOn = false;
static void flapInit() {
  lives = 0; fY = 26; fV = 0; fOn = false;
  for (int i = 0; i < 3; i++) { fX[i] = 130 + i * 50; fG[i] = 8 + rnd(22); }
}
static void flapTick() {
  if (pA || pU) { fOn = true; fV = -2.4; sfx(900, 30); }
  int gap = maxi(21, 27 - idiv(score, 6));
  if (fOn) {
    fV += 0.27; fY += fV;
    float sp = clampf(1.3 + score * 0.03, 1.3, 2.4);
    for (int i = 0; i < 3; i++) {
      float was = fX[i];
      fX[i] = fX[i] - sp;
      if (was >= 20 && fX[i] < 20) { score++; good(); }
      if (fX[i] < -12) { fX[i] = fX[i] + 150; fG[i] = 5 + rnd(51 - gap); }
      if (fX[i] < 29 && fX[i] > 11 && (fY < fG[i] - 1 || fY + 6 > fG[i] + gap)) over = true;
    }
    if (fY > 54 || fY < -8) over = true;
    if (over) { ledR = true; hurt(); }
  }
  line(0, 61, 127, 61, 1);
  for (int i = 0; i < 3; i++) {
    int x = toInt(fX[i]);
    for (int k = 0; k < 2; k++) {
      int ya = k == 0 ? 0 : fG[i] + gap;
      int h = k == 0 ? fG[i] : 61 - ya;
      box(x + 1, ya, 8, h, 1);
      line(x + 4, ya + 1, x + 4, ya + h - 2, 0);
      for (int j = ya + 3; j < ya + h - 1; j += 5) { px(x, j, 1); px(x + 9, j + 1, 1); }
    }
  }
  spr(18, toInt(fY), 11, fV < 0 ? S_VULT1 : S_VULT2, false);
  int w = numw(score);
  box(62 - w, 1, w * 2 + 3, 16, 0); num(64 - w, 2, score, 2, 1);
  if (!fOn) { box(20, 44, 88, 11, 0); ctext(46, "A: KANAT CIRP", 1); }
}

// ================================================================ 4 RODEO (MPU)
static float rA = 0, rV = 0;
static int rT = 0, rK = 0;
static void rodeoInit() { rA = 0; rV = 0; rT = 0; rK = 45; }
static void rodeoTick() {
  rT++;
  float hard = clampf(rT * 0.0012, 0, 2.2);
  rK--;
  if (rK <= 0) {
    float k = 1.6 + hard;
    rV += rnd(2) == 0 ? k : -k;
    rK = 18 + rnd(maxi(8, 40 - idiv(rT, 60)));
    sfx(130 + rnd(60), 50);
  }
  rV += rA * 0.006 + steerX() * 0.007;
  rV = rV * 0.93;
  rA += rV;
  if (rT % 30 == 0) score++;
  if (score > 0 && score % 10 == 0 && rT % 30 == 0) good();
  if (absf(rA) > 30) ledR = true; else ledG = true;
  if (absf(rA) > 50) { hurt(); loseLife(); rA = 0; rV = 0; rK = 45; }
  hud();
  int j = toInt(sinf(rT * 0.55) * 3);
  int bX = 52, bY = 38 + j;
  line(0, 57, 127, 57, 1);
  for (int i = 0; i < 128; i += 16) line(i, 18, i, 22, 1);
  line(0, 20, 127, 20, 1);
  spr(bX, bY, 24, S_BULL, false);
  float r = rA * 0.0175;
  int sx = bX + 12, sy = bY + 2;
  int hx = sx + toInt(sinf(r) * 14), hy = sy - toInt(cosf(r) * 14);
  line(sx, sy, hx, hy, 1); line(sx + 1, sy, hx + 1, hy, 1);
  line(sx, sy, sx - 3, sy + 6, 1);
  line(idiv(sx + hx, 2), idiv(sy + hy, 2), sx - 7, sy + 1, 1);
  line(idiv(sx + hx, 2), idiv(sy + hy, 2), hx + 8, hy - 2 + j, 1);
  disc(hx, hy - 2, 2, 1); box(hx - 4, hy - 5, 9, 1, 1); box(hx - 2, hy - 8, 5, 3, 1);
  frame(14, 59, 100, 5, 1);
  box(62 + toInt(rA * 0.9), 60, 4, 3, 1);
  text(48, 0, "SN", 1, 1);
}

// ================================================================ 5 ALTIN LABIRENTI (MPU)
static const char* MAPS =
  "S..#....#......."
  "##.#.##.#.####.#"
  "...#.#$.#.#$...."
  ".###.####.####.#"
  "................"
  ".####.##.#####.#"
  "$...#..O.....#E."

  "S....#......#..."
  "###.O#.####.#.#."
  "....##.#$.#...#."
  ".##....##.####O."
  ".#$##.#......#.."
  ".#.##.#.####.##."
  ".........O.$.#E."

  "S...O.......O..$"
  ".O....O..O......"
  "....O.......O..O"
  "O.$....O.O......"
  "....O.......O.O."
  ".O.....O.$......"
  "...O.......O..OE"

  "S.#$...#........"
  "..#.#.#.##.#.##."
  "#...#...#..#..#."
  "..####.##.#O.#.$"
  ".#....O......#.#"
  ".#.##.####.##..."
  "...#$......#..OE";
static float mX = 0, mY = 0, mVX = 0, mVY = 0;
static int mGot = 0, mTime = 0;
static int mSX = 0, mSY = 0;
static int mCell(int cx, int cy) {
  if (cx < 0 || cy < 0 || cx > 15 || cy > 6) return 35;
  return chr(MAPS, ((level - 1) % 4) * 112 + cy * 16 + cx);
}
static void mazeHome() { mX = mSX; mY = mSY; mVX = 0; mVY = 0; wait = 20; }
static void mazeLevel() {
  mGot = 0; mTime = 1800;
  for (int i = 0; i < 112; i++) if (mCell(i % 16, idiv(i, 16)) == 83) { mSX = (i % 16) * 8 + 4; mSY = idiv(i, 16) * 8 + 4; }
  mazeHome();
}
static bool mWall(float x, float y) {     // 4x4 kulce
  return mCell(toInt(floorf((x - 2) / 8)), toInt(floorf((y - 2) / 8))) == 35
      || mCell(toInt(floorf((x + 1.9) / 8)), toInt(floorf((y - 2) / 8))) == 35
      || mCell(toInt(floorf((x - 2) / 8)), toInt(floorf((y + 1.9) / 8))) == 35
      || mCell(toInt(floorf((x + 1.9) / 8)), toInt(floorf((y + 1.9) / 8))) == 35;
}
static void mazeTick() {
  mTime--;
  if (wait > 0) wait--;
  else {
    mVX = clampf((mVX + steerX() * 0.0016) * 0.96, -1.8, 1.8);
    mVY = clampf((mVY + steerY() * 0.0016) * 0.96, -1.8, 1.8);
    if (mWall(mX + mVX, mY)) mVX = -mVX * 0.3; else mX += mVX;
    if (mWall(mX, mY + mVY)) mVY = -mVY * 0.3; else mY += mVY;
  }
  int cx = toInt(mX / 8), cy = toInt(mY / 8);
  int c = mCell(cx, cy);
  float ddx = mX - (cx * 8 + 4), ddy = mY - (cy * 8 + 4);
  int goldBit = 0, g = 0;
  for (int i = 0; i < 112; i++) if (mCell(i % 16, idiv(i, 16)) == 36) {
    if (i == cy * 16 + cx) goldBit = 1 << g;
    if (((mGot >> g) & 1) == 0) {
      int x = (i % 16) * 8 + 4, y = 8 + idiv(i, 16) * 8 + 4;
      line(x, y - 2, x + 2, y, 1); line(x + 2, y, x, y + 2, 1); line(x, y + 2, x - 2, y, 1); line(x - 2, y, x, y - 2, 1);
    }
    g++;
  }
  if (c == 36 && (mGot & goldBit) == 0) { mGot = mGot | goldBit; score += 10; good(); }
  bool dead = c == 79 && ddx * ddx + ddy * ddy < 9;
  if (dead || mTime <= 0) { hurt(); loseLife(); if (mTime <= 0) mTime = 1800; mazeHome(); }
  hud();
  text(48, 0, "SURE", 1, 1); num(76, 0, idiv(maxi(mTime, 0), 30), 1, 1);
  for (int i = 0; i < 112; i++) {
    int k = mCell(i % 16, idiv(i, 16)), x = (i % 16) * 8, y = 8 + idiv(i, 16) * 8;
    if (k == 35) { for (int a = 0; a < 8; a++) for (int b = 0; b < 8; b++) if ((a + b) % 2 == 0 || a == 0 || b == 0) px(x + a, y + b, 1); }
    if (k == 79) ring(x + 4, y + 4, 3, 1);
    if (k == 69) { frame(x, y, 8, 8, 1); if (tk % 16 < 8) box(x + 2, y + 2, 4, 4, 1); }
  }
  box(toInt(mX) - 2, 8 + toInt(mY) - 2, 4, 4, 1);
  if (c == 69 && wait == 0 && !over && ddx * ddx + ddy * ddy < 12) {
    score += 20 + idiv(mTime, 60); level++; songWin(); ledG = true; mazeLevel();
  }
}

// ================================================================ 6 MADEN ARABASI (MPU)
static float cX = 60;
static float oX[7];
static float oY[7];
static int oK[7];                         // 0 bos 1 kaya 2 altin
static int cSafe = 0;
static void cartInit() { cX = 60; cSafe = 30; for (int i = 0; i < 7; i++) oK[i] = 0; }
static void cartTick() {
  if (cSafe > 0) cSafe--;
  cX = clampf(cX + steerX() * 0.035, 2, 112);
  float sp = clampf(1.1 + score * 0.006, 1.1, 2.6);
  if (tk % maxi(9, 22 - idiv(score, 20)) == 0) {
    for (int i = 0; i < 7; i++) if (oK[i] == 0) {
      oK[i] = rnd(100) < 60 ? 1 : 2; oX[i] = 4 + rnd(118); oY[i] = 6; break;
    }
  }
  for (int i = 0; i < 7; i++) {
    if (oK[i] == 0) continue;
    oY[i] = oY[i] + sp;
    if (oY[i] > 48 && oY[i] < 60 && oX[i] > cX - 3 && oX[i] < cX + 17) {
      if (oK[i] == 2) { score += 5; good(); ledG = true; oK[i] = 0; }
      else if (cSafe == 0) { hurt(); loseLife(); cSafe = 45; oK[i] = 0; }
    }
    if (oY[i] > 62) { if (oK[i] == 1) score++; oK[i] = 0; }
  }
  line(0, 8, 127, 8, 1);
  for (int i = 0; i < 128; i += 12) { line(i, 8, i + 4, 11, 1); line(i + 4, 11, i + 8, 8, 1); }
  for (int i = 0; i < 7; i++) {
    int x = toInt(oX[i]), y = toInt(oY[i]);
    if (oK[i] == 1) { disc(x, y, 3, 1); px(x - 1, y - 1, 0); px(x + 1, y, 0); }
    if (oK[i] == 2) spr(x - 3, y - 3, 7, S_STAR, false);
  }
  if (cSafe == 0 || tk % 4 < 2) {
    int x = toInt(cX);
    spr(x + 3, 44, 8, S_MAN8, false);
    box(x, 51, 14, 7, 1); box(x + 2, 53, 10, 1, 0);
    disc(x + 3, 60, 2, 1); disc(x + 11, 60, 2, 1); px(x + 3, 60, 0); px(x + 11, 60, 0);
  }
  line(0, 63, 127, 63, 1);
  box(0, 0, 128, 8, 0); hud();
}

// ================================================================ 7 SISE ATISI
static float aX = 64, aY = 30;
static float bsX[5];
static int bsY[5];
static float bsV[5];
static int bsS[5];                        // 1 saglam, <0 kiriliyor, 0 bos
static int ammo = 6, aTime = 0, aFlash = 0, aLoad = 0;
static void shootInit() {
  lives = 0; aX = 64; aY = 30; ammo = 6; aTime = 1350; aFlash = 0; aLoad = 0;
  for (int i = 0; i < 5; i++) bsS[i] = 0;
}
static void shootTick() {
  aTime--;
  aX = clampf(aX + joyX * 0.032, 2, 125); aY = clampf(aY + joyY * 0.032, 10, 60);
  if (aFlash > 0) aFlash--;
  if (aLoad > 0) { aLoad--; if (aLoad == 0) { ammo = 6; sfx(1200, 50); } }
  if (tk % 14 == 0) {
    int i = rnd(5);
    if (bsS[i] == 0) {
      bool r = rnd(2) == 0;
      bsS[i] = 1; bsY[i] = 14 + rnd(3) * 16; bsX[i] = r ? -6 : 128;
      bsV[i] = (0.5 + rnd(10) * 0.1 + score * 0.004) * (r ? 1 : -1);
    }
  }
  if (pB && aLoad == 0 && ammo < 6) { aLoad = 24; sfx(500, 40); }
  if (pA && aLoad == 0) {
    if (ammo == 0) sfx(300, 30);
    else {
      ammo--; aFlash = 3; sfx(150, 60);
      for (int i = 0; i < 5; i++)
        if (bsS[i] == 1 && aX > bsX[i] - 2 && aX < bsX[i] + 8 && aY > bsY[i] - 2 && aY < bsY[i] + 13) {
          bsS[i] = -8; score += absf(bsV[i]) > 1.1 ? 3 : 1; note(2400, 50); break;
        }
    }
  }
  if (aFlash > 0) ledR = true;
  for (int k = 0; k < 3; k++) line(0, 26 + k * 16, 127, 26 + k * 16, 1);
  for (int i = 0; i < 5; i++) {
    int x = toInt(bsX[i]), y = bsY[i];
    if (bsS[i] == 1) {
      bsX[i] = bsX[i] + bsV[i];
      box(x + 2, y, 2, 4, 1); box(x, y + 4, 6, 8, 1); box(x + 1, y + 6, 4, 3, 0);
      if (bsX[i] < -8 || bsX[i] > 130) bsS[i] = 0;
    } else if (bsS[i] < 0) {
      bsS[i] = bsS[i] + 1;
      for (int k = 0; k < 9; k++) px(x - 4 + rnd(14), y + rnd(14), 1);
    }
  }
  int x = toInt(aX), y = toInt(aY);
  ring(x, y, 5, 2); line(x - 7, y, x - 2, y, 2); line(x + 2, y, x + 7, y, 2);
  line(x, y - 7, x, y - 2, 2); line(x, y + 2, x, y + 7, 2);
  box(0, 0, 128, 9, 0);
  num(0, 0, score, 1, 1);
  if (aLoad > 0) text(40, 0, "DOLUYOR", 1, 1);
  else if (ammo == 0) text(40, 0, "B:DOLDUR", 1, 1);
  else for (int i = 0; i < ammo; i++) box(42 + i * 5, 0, 3, 7, 1);
  num(110, 0, idiv(maxi(aTime, 0), 30), 1, 1);
  if (aTime <= 0) over = true;
}

// ================================================================ 8 KAKTUS KOSUSU
static float hY = 0, hV = 0;
static float hX[2];
static int hK[2];                         // 1 kaktus 2 cift kaktus 3 akbaba
static int hT = 0;
static void runInit() { lives = 0; hY = 0; hV = 0; hT = 0; hX[0] = 140; hX[1] = 215; hK[0] = 1; hK[1] = 1; }
static void runTick() {
  hT++;
  float sp = clampf(2.0 + score * 0.008, 2.0, 4.2);
  bool duck = (btnB || joyY > 50);
  if ((pA || pU) && hY == 0) { hV = 4.1; sfx(700, 40); }
  if (hV != 0 || hY > 0) {
    hY += hV; hV -= duck ? 0.75 : 0.36;
    if (hY <= 0) { hY = 0; hV = 0; }
  }
  bool low = duck && hY == 0;
  if (hT % 5 == 0) score++;
  if (score % 100 == 0 && hT % 5 == 0) good();
  for (int i = 0; i < 2; i++) {
    hX[i] = hX[i] - sp;
    if (hX[i] < -18) {
      float other = hX[1 - i];
      hX[i] = (other > 60 ? other : 60) + 72 + rnd(50);
      int r = rnd(10);
      hK[i] = score > 80 && r < 3 ? 3 : (score > 40 && r < 6 ? 2 : 1);
    }
    int w = hK[i] == 2 ? 15 : (hK[i] == 3 ? 10 : 7);
    if (hX[i] < 22 && hX[i] + w > 12) {
      if (hK[i] == 3) { if (!low && hY < 16) over = true; }
      else if (hY < 9) over = true;
    }
  }
  if (over) { hurt(); ledR = true; }
  line(0, 58, 127, 58, 1);
  for (int i = 0; i < 6; i++) { int x = 127 - toInt(hT * sp + i * 23) % 128; px(x, 61, 1); px(x + 1, 61, 1); }
  int mx = 127 - idiv(hT, 4) % 190;
  line(mx, 57, mx + 10, 34, 1); line(mx + 10, 34, mx + 28, 34, 1); line(mx + 28, 34, mx + 38, 57, 1);
  for (int i = 0; i < 2; i++) {
    int x = toInt(hX[i]);
    if (hK[i] == 3) spr(x, 40, 11, tk % 10 < 5 ? S_VULT1 : S_VULT2, true);
    else { spr(x, 46, 8, S_CACTUS, false); if (hK[i] == 2) spr(x + 8, 46, 8, S_CACTUS, true); }
  }
  int y = 46 - toInt(hY);
  spr(9, y, 15, (hT % 8 < 4 || hY > 0) ? S_HORSE1 : S_HORSE2, false);
  if (low) { box(13, 44, 9, 4, 0); box(12, 49, 7, 2, 1); }
  num(0, 0, score, 1, 1);
}

// ================================================================ 9 CINGIRAKLI YILAN
static uint8_t sX[200];
static uint8_t sY[200];
static int sLen = 4, sDir = 2, sNew = 2, sFX = 0, sFY = 0;
static void snakeFood() {
  for (int t = 0; t < 200; t++) {
    sFX = rnd(31); sFY = rnd(13);
    bool ok = true;
    for (int i = 0; i < sLen; i++) if (sX[i] == sFX && sY[i] == sFY) ok = false;
    if (ok) return;
  }
}
static void snakeInit() {
  lives = 0; sLen = 4; sDir = 2; sNew = 2;
  for (int i = 0; i < 4; i++) { sX[i] = 10 - i; sY[i] = 6; }
  snakeFood();
}
static void snakeTick() {
  int d = joyDir();
  if (d > 0 && absi(d - sDir) != 2) sNew = d;
  if (tk % maxi(2, 5 - idiv(sLen, 14)) == 0) {
    sDir = sNew;
    int nx = sX[0] + DX[sDir], ny = sY[0] + DY[sDir];
    if (nx < 0 || ny < 0 || nx > 30 || ny > 12) over = true;
    for (int i = 0; i < sLen - 1; i++) if (sX[i] == nx && sY[i] == ny) over = true;
    if (over) { hurt(); ledR = true; }
    else {
      bool eat = nx == sFX && ny == sFY;
      if (eat && sLen < 199) sLen++;
      for (int i = sLen - 1; i > 0; i--) { sX[i] = sX[i - 1]; sY[i] = sY[i - 1]; }
      sX[0] = nx; sY[0] = ny;
      if (eat) { score++; good(); snakeFood(); ledG = true; }
    }
  }
  num(0, 0, score, 1, 1); text(74, 0, "CINGIRAK", 1, 1);
  frame(0, 8, 128, 56, 1);
  for (int i = 0; i < sLen; i++) {
    int x = 2 + sX[i] * 4, y = 10 + sY[i] * 4;
    if (i == 0) box(x, y, 4, 4, 1);
    else if (i == sLen - 1) { if (tk % 6 < 3) box(x, y + 1, 3, 1, 1); else box(x + 1, y, 1, 3, 1); }
    else if (i % 2 == 0) box(x, y, 3, 3, 1);
    else frame(x, y, 3, 3, 1);
  }
  int x = 2 + sFX * 4, y = 10 + sFY * 4;
  if (tk % 10 < 7) { px(x + 1, y, 1); box(x, y + 1, 3, 1, 1); px(x + 1, y + 2, 1); }
}

// ================================================================ 10 FICI KIRMA
static uint8_t kB[40];
static float kP = 52, kX = 64, kY = 50, kVX = 1, kVY = -1.5;
static bool kOn = false;
static void brickLevel() { for (int i = 0; i < 40; i++) kB[i] = (level > 1 && i < 10) ? 2 : 1; kOn = false; }
static void brickInit() { kP = 52; brickLevel(); }
static void brickTick() {
  kP = clampf(kP + joyX * 0.042, 0, 106);
  if (!kOn) {
    kX = kP + 11; kY = 56;
    if (pA) { kOn = true; kVX = rnd(2) == 0 ? 0.8 : -0.8; kVY = -1.5 - level * 0.12; sfx(900, 40); }
  } else {
    for (int s = 0; s < 2 && kOn; s++) {
      kX += kVX * 0.5; kY += kVY * 0.5;
      if (kX < 1) { kX = 1; kVX = absf(kVX); }
      if (kX > 126) { kX = 126; kVX = -absf(kVX); }
      if (kY < 10) { kY = 10; kVY = absf(kVY); }
      if (kVY > 0 && kY > 57 && kY < 61 && kX > kP - 1 && kX < kP + 23) {
        kVY = -absf(kVY); kVX = (kX - kP - 11) * 0.15; kY = 57; sfx(600, 25);
      }
      if (kY >= 12 && kY < 36) {
        int i = idiv(toInt(kY) - 12, 6) * 10 + mini(9, toInt(kX / 12.8));
        if (kB[i] > 0) {
          kB[i] = kB[i] - 1; kVY = -kVY; score++; sfx(1300, 25);
          int left = 0;
          for (int q = 0; q < 40; q++) left += kB[q];
          if (left == 0) { level++; score += 20; songWin(); brickLevel(); }
        }
      }
      if (kY > 64) { hurt(); loseLife(); kOn = false; ledR = true; }
    }
  }
  hud();
  line(0, 8, 127, 8, 1);
  for (int i = 0; i < 40; i++) if (kB[i] > 0) {
    int x = toInt((i % 10) * 12.8), y = 12 + idiv(i, 10) * 6;
    box(x + 1, y, 11, 5, 1);
    line(x + 4, y, x + 4, y + 4, 0); line(x + 8, y, x + 8, y + 4, 0);
    if (kB[i] == 2) line(x + 2, y + 2, x + 10, y + 2, 0);
  }
  box(toInt(kP), 59, 22, 2, 1); box(toInt(kP) + 5, 61, 12, 1, 1);
  box(toInt(kX) - 1, toInt(kY) - 1, 3, 3, 1);
  if (!kOn) ctext(42, "A: FIRLAT", 1);
}

// ================================================================ 11 SALOON PONG
static float gP = 28, gE = 28, gX = 64, gY = 34, gVX = 1.5, gVY = 0.6;
static void pongServe(int d) {
  gX = 64; gY = 20 + rnd(30); gVX = clampf(1.4 + score * 0.08, 1.4, 3.2) * d; gVY = rnd(2) == 0 ? 0.7 : -0.7; wait = 25;
}
static void pongInit() { gP = 28; gE = 28; pongServe(1); }
static void pongTick() {
  gP = clampf(gP + joyY * 0.028, 9, 48);
  float es = clampf(0.75 + score * 0.06, 0.75, 1.7);
  if (gY > gE + 9) gE += es;
  if (gY < gE + 6) gE -= es;
  gE = clampf(gE, 9, 48);
  if (wait > 0) wait--;
  else { gX += gVX; gY += gVY; }
  if (gY < 10) { gY = 10; gVY = absf(gVY); sfx(500, 20); }
  if (gY > 61) { gY = 61; gVY = -absf(gVY); sfx(500, 20); }
  if (gVX < 0 && gX < 8 && gX > 2 && gY > gP - 2 && gY < gP + 17) { gX = 8; gVX = clampf(-gVX * 1.05, 0, 3.6); gVY = (gY - gP - 7.5) * 0.2; sfx(800, 25); }
  if (gVX > 0 && gX > 119 && gX < 125 && gY > gE - 2 && gY < gE + 17) { gX = 119; gVX = -clampf(gVX * 1.05, 0, 3.6); gVY = (gY - gE - 7.5) * 0.22; sfx(700, 25); }
  if (gX < -2) { hurt(); loseLife(); pongServe(1); ledR = true; }
  if (gX > 130) { score++; good(); pongServe(-1); ledG = true; }
  hud();
  line(0, 8, 127, 8, 1);
  for (int y = 10; y < 64; y += 6) box(63, y, 1, 3, 1);
  box(4, toInt(gP), 3, 15, 1); box(121, toInt(gE), 3, 15, 1);
  disc(toInt(gX), toInt(gY), 1, 1);
}

// ================================================================ 12 BLOK YAGMURU
static const char* PCS =
  "..X...X...X...X." "..X..XX...X....." ".....XX..XX....." "..X..XX..X......"
  ".X...XX...X....." ".X...X...XX....." "..X...X..XX.....";
static uint8_t tB[200];                   // 10 x 20
static int tP = 0, tN = 0, tR = 0, tX = 3, tY = 0, tT = 0, tL = 0, tRep = 0;
static bool tCell(int p, int r, int x, int y) {
  int i = y * 4 + x;
  if (r == 1) i = 12 + y - x * 4;
  if (r == 2) i = 15 - y * 4 - x;
  if (r == 3) i = 3 - y + x * 4;
  return chr(PCS, p * 16 + i) == 88;
}
static bool tFit(int r, int px0, int py0) {
  for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (tCell(tP, r, x, y)) {
    int cx = px0 + x, cy = py0 + y;
    if (cx < 0 || cx > 9 || cy > 19) return false;
    if (cy >= 0 && tB[cy * 10 + cx] > 0) return false;
  }
  return true;
}
static void tSpawn() {
  tP = tN; tN = rnd(7); tR = 0; tX = 3; tY = -1; tT = 0;
  if (!tFit(tR, tX, tY)) { over = true; songLose(); }
}
static void tetInit() { lives = 0; tL = 0; for (int i = 0; i < 200; i++) tB[i] = 0; tN = rnd(7); tSpawn(); }
static void tLock() {
  for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)
    if (tCell(tP, tR, x, y) && tY + y >= 0) tB[(tY + y) * 10 + tX + x] = 1;
  int n = 0;
  for (int y = 19; y >= 0; y--) {
    bool full = true;
    for (int x = 0; x < 10; x++) if (tB[y * 10 + x] == 0) full = false;
    if (full) {
      n++;
      for (int k = y; k > 0; k--) for (int x = 0; x < 10; x++) tB[k * 10 + x] = tB[(k - 1) * 10 + x];
      for (int x = 0; x < 10; x++) tB[x] = 0;
      y++;
    }
  }
  if (n > 0) { tL += n; score += n * n * 10; level = 1 + idiv(tL, 8); good(); ledG = true; }
  else sfx(200, 30);
  tSpawn();
}
static void tetTick() {
  int d = joyDir();
  bool mv = pL || pR;
  if (d == 2 || d == 4) { tRep++; if (tRep > 7 && tRep % 2 == 0) mv = true; } else tRep = 0;
  if (mv) { int s = d == 2 ? 1 : -1; if (tFit(tR, tX + s, tY)) tX += s; }
  if (pA || pU) {
    int r = (tR + 1) % 4;
    if (tFit(r, tX, tY)) tR = r;
    else if (tFit(r, tX - 1, tY)) { tR = r; tX--; }
    else if (tFit(r, tX + 1, tY)) { tR = r; tX++; }
    sfx(1000, 20);
  }
  tT++;
  if (pB) { while (tFit(tR, tX, tY + 1)) tY++; tLock(); }
  else if (tT >= (d == 3 ? 2 : maxi(3, 20 - level * 2))) {
    tT = 0;
    if (tFit(tR, tX, tY + 1)) tY++; else tLock();
  }
  frame(47, 0, 34, 64, 1);
  for (int i = 0; i < 200; i++) if (tB[i] > 0) box(49 + (i % 10) * 3, 2 + idiv(i, 10) * 3, 2, 2, 1);
  for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
    if (tCell(tP, tR, x, y) && tY + y >= 0) box(49 + (tX + x) * 3, 2 + (tY + y) * 3, 3, 3, 1);
    if (tCell(tN, 0, x, y)) box(96 + x * 4, 14 + y * 4, 3, 3, 1);
  }
  text(88, 2, "SIRA", 1, 1);
  text(4, 2, "PUAN", 1, 1); num(4, 12, score, 1, 1);
  text(4, 28, "SEVIYE", 1, 1); num(4, 38, level, 1, 1);
  spr(100, 46, 10, S_COWBOY, false);
}

// ================================================================ 13 SERIF HAFIZASI
static uint8_t zS[100];
static int zN = 0, zI = 0, zT = 0, zM = 0, zShow = 0;  // zM 0 goster 1 oyuncu
static void simonNext() { zS[zN] = 1 + rnd(4); zN++; zI = 0; zT = -20; zM = 0; zShow = 0; }
static void simonInit() { zN = 0; simonNext(); }
static int zTone(int d) { return d == 1 ? 1047 : (d == 2 ? 784 : (d == 3 ? 523 : 659)); }
static void arrow(int d, bool on) {
  int cx = 64 + DX[d] * 24, cy = 36 + DY[d] * 17;
  for (int k = 0; k < 8; k++) {
    int tx = cx + DX[d] * (4 - k), ty = cy + DY[d] * (4 - k);
    for (int j = -k; j <= k; j++) if (on || k == 7 || j == -k || j == k) px(tx + DY[d] * j, ty + DX[d] * j, 1);
  }
}
static void simonTick() {
  zT++;
  if (zM == 0) {
    int on = maxi(6, 14 - idiv(zN, 2));
    zShow = 0;
    if (zT >= 0) {
      int st = zT % (on + 5);
      if (st == 0) sfx(zTone(zS[zI]), on * 30);
      if (st < on) zShow = zS[zI];
      if (st == on + 4) { zI++; if (zI >= zN) { zM = 1; zI = 0; zT = 0; } }
    }
  } else {
    int d = pU ? 1 : (pR ? 2 : (pD ? 3 : (pL ? 4 : 0)));
    if (zT > 8) zShow = 0;
    if (d > 0) {
      zShow = d; zT = 0;
      if (d == zS[zI]) {
        sfx(zTone(d), 150); zI++;
        if (zI >= zN) { score++; if (zN >= 99) over = true; else { simonNext(); note(0, 200); } }
      } else { hurt(); loseLife(); zI = 0; zT = -30; zM = 0; }
    }
  }
  if (zShow == 1 || zShow == 3) ledR = true;
  if (zShow == 2 || zShow == 4) ledG = true;
  hud();
  for (int d = 1; d < 5; d++) arrow(d, zShow == d);
  spr(61, 33, 7, S_STAR, false);
  text(2, 56, zM == 0 ? "IZLE" : "TEKRARLA", 1, 1);
}

// ================================================================ 14 SANSLI FISEK
static int uPos = 0, uBul = 0, uPot = 0, uT = 0, uRes = 0;
static void luckRound() { uPos = 0; uBul = rnd(6); uPot = 0; uT = 0; uRes = 0; }
static void luckInit() { luckRound(); }
static void luckTick() {
  if (uT > 0) {
    uT--;
    if (uT == 0 && uRes > 1) luckRound();
  } else if (pA) {
    if (uPos == uBul) { uRes = 2; uT = 50; uPot = 0; sfx(120, 150); note(90, 200); loseLife(); ledR = true; }
    else { uPos++; uPot = uPot == 0 ? 5 : uPot * 2; uRes = 1; uT = 12; sfx(1800, 25); }
  } else if (pB && uPot > 0) { score += uPot; uRes = 3; uT = 40; songWin(); }
  if (uRes == 2 && uT > 35) ledR = true;
  if (uRes == 3) ledG = true;
  hud();
  ring(28, 34, 18, 1); disc(28, 34, 2, 1);
  for (int i = 0; i < 6; i++) {
    float a = (i - uPos) * 1.0472 - 1.5708;
    int x = 28 + toInt(cosf(a) * 11), y = 34 + toInt(sinf(a) * 11);
    if (uRes == 2 && i == uBul) disc(x, y, 3, 1); else ring(x, y, 4, 1);
    if (i < uPos) px(x, y, 1);
  }
  line(28, 11, 25, 7 + 1, 1); line(28, 11, 31, 8, 1);
  if (uRes == 2) { int h = mini(18, 50 - uT); box(97, 34 - h, 6, 3, 1); box(94, 37 - h, 12, 1, 1); ctext(56, "BAM! SAPKA UCTU", 1); }
  else { box(97, 31, 6, 3, 1); box(94, 34, 12, 1, 1); }
  box(92, 36, 16, 14, 1); line(92, 40, 107, 40, 0); line(92, 45, 107, 45, 0);
  text(52, 12, "KASA", 1, 1); num(80, 12, uPot, 1, 1);
  if (uRes == 3) ctext(56, "ALTINLAR SENIN!", 1);
  else if (uRes != 2) text(10, 56, "A:CEK   B:KASAYI AL", 1, 1);
}

// ================================================================ 15 DONANIM TESTI
static int qT = 0;
static void testInit() { qT = 0; lives = 0; }
static void testTick() {
  qT++;
  if (pA) sfx(1000, 80);
  if (pB) sfx(1500, 80);
  if (pJ) sfx(2000, 80);
  ledR = qT % 30 < 15; ledG = !ledR;
  text(0, 0, "DONANIM TESTI", 1, 1);
  text(0, 12, "A", 1, 1); text(16, 12, "B", 1, 1); text(32, 12, "JOY", 1, 1);
  if (btnA) box(7, 12, 6, 7, 1); else frame(7, 12, 6, 7, 1);
  if (btnB) box(23, 12, 6, 7, 1); else frame(23, 12, 6, 7, 1);
  if (btnJ) box(51, 12, 6, 7, 1); else frame(51, 12, 6, 7, 1);
  frame(4, 24, 28, 28, 1); box(17 + idiv(joyX, 9), 37 + idiv(joyY, 9), 3, 3, 1); text(0, 55, "STICK", 1, 1);
  frame(44, 24, 28, 28, 1);
  if (hasMpu) box(57 + idiv(tiltX, 9), 37 + idiv(tiltY, 9), 3, 3, 1); else text(47, 35, "YOK", 1, 1);
  text(44, 55, "GYRO", 1, 1);
  text(80, 26, ledR ? "KIRMIZI" : "YESIL", 1, 1); text(80, 36, "LED", 1, 1);
  text(80, 55, "START:X", 1, 1);
}

// ================================================================ MENU
static const int NG = 15;
static const char* NAMES[] = {
  "DUELLO", "DINAMITCI", "UCAN AKBABA", "RODEO", "ALTIN LABIRENTI", "MADEN ARABASI", "SISE ATISI",
  "KAKTUS KOSUSU", "CINGIRAKLI YILAN", "FICI KIRMA", "SALOON PONG", "BLOK YAGMURU", "SERIF HAFIZASI",
  "SANSLI FISEK", "DONANIM TESTI"
};
static const char* HELP1[] = {
  "VUR! YAZINCA", "JOYSTICK: YURU", "A: KANAT CIRP", "KARTI EGEREK", "KARTI EGEREK", "KARTI EGEREK",
  "JOYSTICK: NISAN", "A: ZIPLA", "JOYSTICK: YON", "JOYSTICK: SAG/SOL", "JOYSTICK: YUKARI/", "JOYSTICK: TASI",
  "OKLARI IZLE,", "A: TETIGI CEK", "BUTONLARI VE"
};
static const char* HELP2[] = {
  "HEMEN A YA BAS", "A: DINAMIT KOY", "KAKTUSE CARPMA", "BOGADA KAL", "ALTINLARI TOPLA", "KAYADAN KAC",
  "A: ATES B: DOLDUR", "B/ASAGI: EGIL", "KUYRUGUNU ISIRMA", "A: TOPU FIRLAT", "ASAGI", "A: DONDUR B: BIRAK",
  "JOYSTICKLE TEKRARLA", "B: KASAYI AL", "MODULLERI DENE"
};
static int scr = 0, cur = 0, sT = 0;      // 0 acilis 1 menu 2 bilgi 3 oyun 4 bitti 5 mola
static bool newHi = false;

static bool isMpuGame(int g) { return g >= 3 && g <= 5; }
static void gInit(int g) {
  score = 0; lives = 3; level = 1; over = false; wait = 0;
  if (isMpuGame(g)) tiltZero = true;
  if (g == 0) duelInit(); else if (g == 1) bombInit(); else if (g == 2) flapInit();
  else if (g == 3) rodeoInit(); else if (g == 4) mazeLevel(); else if (g == 5) cartInit();
  else if (g == 6) shootInit(); else if (g == 7) runInit(); else if (g == 8) snakeInit();
  else if (g == 9) brickInit(); else if (g == 10) pongInit(); else if (g == 11) tetInit();
  else if (g == 12) simonInit(); else if (g == 13) luckInit(); else testInit();
}
static void gTick(int g) {
  if (g == 0) duelTick(); else if (g == 1) bombTick(); else if (g == 2) flapTick();
  else if (g == 3) rodeoTick(); else if (g == 4) mazeTick(); else if (g == 5) cartTick();
  else if (g == 6) shootTick(); else if (g == 7) runTick(); else if (g == 8) snakeTick();
  else if (g == 9) brickTick(); else if (g == 10) pongTick(); else if (g == 11) tetTick();
  else if (g == 12) simonTick(); else if (g == 13) luckTick(); else testTick();
}
static void go(int s) { scr = s; sT = 0; }
static void openGame(int g) { cur = g; go(2); }

static void splash() {
  if (sT == 1) songIntro();
  disc(64, 44, 18, 1); box(0, 48, 128, 16, 0); line(0, 48, 127, 48, 1);
  spr(10, 36, 8, S_CACTUS, false); spr(110, 36, 8, S_CACTUS, true);
  spr(-20 + sT * 2, 36, 15, sT % 8 < 4 ? S_HORSE1 : S_HORSE2, false);
  ctext(1, "KOVBOY", 2); ctext(17, "ARCADE", 1);
  if (sT % 20 < 12) ctext(54, "START'A BAS", 1);
  ledR = sT % 16 < 8; ledG = !ledR;
  if (sT > 80) sT = 2;
  if (pS) go(1);
}
static void menu() {
  if (pD) { cur = (cur + 1) % NG; }
  if (pU) { cur = (cur + NG - 1) % NG; }
  int d = joyDir();
  if (d == 0) sT = 0;
  if (sT > 12 && sT % 4 == 0 && (d == 1 || d == 3)) { cur = (cur + (d == 3 ? 1 : NG - 1)) % NG; }
  box(0, 0, 128, 10, 1); text(4, 1, "OYUN SEC", 1, 0); num(98, 1, cur + 1, 1, 0); text(110, 1, "/", 1, 0); num(116, 1, NG, 1, 0);
  int top = maxi(0, mini(NG - 5, cur - 2));
  for (int i = 0; i < 5; i++) {
    int g = top + i, y = 13 + i * 10;
    if (g == cur) { box(0, y - 1, 128, 10, 1); }
    int c = g == cur ? 0 : 1;
    text(4, y, NAMES[g], 1, c);
    if (isMpuGame(g)) text(104, y, "GYRO", 1, c);
  }
  if (pS || pA || pJ) openGame(cur);
}
static void info() {
  ctext(2, NAMES[cur], 1); line(0, 12, 127, 12, 1);
  ctext(18, HELP1[cur], 1); ctext(28, HELP2[cur], 1);
  if (isMpuGame(cur) && !hasMpu) ctext(40, "GYRO YOK: JOYSTICK", 1);
  else if (cur < NG - 1) { text(28, 40, "REKOR", 1, 1); num(66, 40, hi[cur], 1, 1); }
  if (sT % 20 < 14) ctext(54, "START:BASLA B:GERI", 1);
  if ((pS || pA) && sT > 3) { gInit(cur); go(3); }
  if (pB) go(1);
}
static void ending() {
  if (sT == 1) {
    newHi = score > hi[cur];
    if (newHi) { hi[cur] = score; saveHi(cur, score); songWin(); } else songLose();
  }
  frame(2, 2, 124, 60, 1);
  ctext(7, newHi ? "YENI REKOR!" : "OYUN BITTI", 1);
  num(64 - numw(score), 20, score, 2, 1);
  text(34, 40, "REKOR", 1, 1); num(72, 40, hi[cur], 1, 1);
  if (sT > 20) ctext(51, "START:TEKRAR B:MENU", 1);
  if (newHi) ledG = sT % 10 < 5; else ledR = sT < 20;
  if (sT > 20 && pS) { gInit(cur); go(3); }
  if (sT > 20 && pB) go(1);
}
static void mola() {
  frame(14, 12, 100, 40, 1);
  ctext(18, "MOLA", 1); ctext(30, "START: DEVAM", 1); ctext(40, "B: MENU", 1);
  if (pS) go(3);
  if (pB) go(1);
}
static void frameTick() {                 // saniyede 30 kez cagrilir
  tk++; sT++;
  readEdges(); cls();
  ledR = false; ledG = false;
  if (scr == 0) splash();
  else if (scr == 1) menu();
  else if (scr == 2) info();
  else if (scr == 3) {
    if (pS) { if (cur == NG - 1) go(1); else go(5); }
    else { gTick(cur); if (over) go(4); }
  }
  else if (scr == 4) ending();
  else mola();
  soundTick();
}

}  // namespace ka
