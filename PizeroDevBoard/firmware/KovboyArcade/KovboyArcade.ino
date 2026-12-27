// KOVBOY ARCADE V1.0 - ESP32-C3-WROOM-02
// Ek kutuphane gerekmez; sadece "esp32 by Espressif Systems" kart paketi.
// Arduino IDE karti: "ESP32C3 Dev Module", USB CDC On Boot: Disabled
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <math.h>

// ------------------------------------------------------------- AYARLAR
// Bir yon ters calisiyorsa DONANIM TESTI ekranina bakip 0 <-> 1 yap.
#define JOY_X_TERS    0
#define JOY_Y_TERS    1
#define JOY_XY_DEGIS  1
#define GYRO_X_TERS   0
#define GYRO_Y_TERS   0
#define GYRO_XY_DEGIS 0
#define SES           3      // buzzer sesi: 0 kapali, 1 cok kisik ... 50 en yuksek

// ------------------------------------------------------------- PINLER (sema)
const int P_JOYX = 0, P_JOYY = 1, P_START = 2, P_BUZ = 3, P_SDA = 4, P_SCL = 5;
const int P_LEDR = 6, P_LEDG = 7, P_JOYSW = 8, P_B = 9, P_A = 10;
const int OLED = 0x3C, MPU = 0x68;

// ------------------------------------------------------------- oyunlar.h yardimcilari
Preferences prefs;
#include "yardimci.h"
static bool testModu = false;                    // seri porttan otomatik test: rekor yazilmaz
static void saveHi(int g, int v) {
  if (testModu) return;
  char k[14]; snprintf(k, sizeof k, "h%d", g);
  prefs.putInt(k, v);
}
#include "oyunlar.h"

// ------------------------------------------------------------- OLED
static bool hasOled = false;
static bool i2cVar(int a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }

static uint8_t eskiFb[1024];
static int i2cHata = 0, i2cToplam = 0;

static bool oledKomut(const uint8_t* c, size_t n) {
  Wire.beginTransmission(OLED); Wire.write((uint8_t)0x00); Wire.write(c, n);
  return Wire.endTransmission() == 0;
}
static bool oledInit() {                         // calisirken tekrar gonderilebilir, goruntuyu bozmaz
  static const uint8_t c[] = {
    0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8,
    0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF };
  return oledKomut(c, sizeof c);
}
static bool oledSayfa(int p) {
  const uint8_t c[] = {0x21, 0, 127, 0x22, (uint8_t)p, 7};
  if (!oledKomut(c, sizeof c)) return false;
  for (int i = 0; i < 128; i += 64) {
    Wire.beginTransmission(OLED); Wire.write((uint8_t)0x40); Wire.write(ka::fb + p * 128 + i, 64);
    if (Wire.endTransmission() != 0) return false;
  }
  memcpy(eskiFb + p * 128, ka::fb + p * 128, 128);
  return true;
}
static void oledFlush() {                        // degisen satirlar + her karede sirayla biri
  static int sira = 0;
  bool ok = true;
  for (int p = 0; p < 8 && ok; p++)
    if (p == sira || memcmp(eskiFb + p * 128, ka::fb + p * 128, 128) != 0) ok = oledSayfa(p);
  sira = (sira + 1) % 8;
  if (ok) i2cHata = 0; else { i2cHata++; i2cToplam++; }
}
static void i2cBasla() {
  // Yarim kalmis bir aktarim SDA'yi tutuyorsa 9 saat darbesiyle birak
  pinMode(P_SDA, INPUT_PULLUP); pinMode(P_SCL, OUTPUT_OPEN_DRAIN);
  for (int i = 0; i < 9; i++) { digitalWrite(P_SCL, LOW); delayMicroseconds(5); digitalWrite(P_SCL, HIGH); delayMicroseconds(5); }
  Wire.begin(P_SDA, P_SCL, 400000); Wire.setTimeOut(20);
}

// ------------------------------------------------------------- MPU6050
static int yuzde(float v) { return constrain((int)v, -100, 100); }
static float gx0 = 0, gy0 = 0, gxF = 0, gyF = 0;
static int mpuHata = 0;
static bool mpuYaz(uint8_t r, uint8_t v) {
  Wire.beginTransmission(MPU); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0;
}
static bool mpuOku(float& x, float& y) {
  Wire.beginTransmission(MPU); Wire.write((uint8_t)0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, 6) != 6) return false;
  int16_t v[3];
  for (int i = 0; i < 3; i++) { int h = Wire.read(); int l = Wire.read(); v[i] = (int16_t)((h << 8) | l); }
  if (v[0] == 0 && v[1] == 0 && v[2] == 0) { mpuYaz(0x6B, 0); return false; }   // sensor uykuda kalmis
  x = v[0] / 16384.0f; y = v[1] / 16384.0f;      // g cinsinden
#if GYRO_XY_DEGIS
  float t = x; x = y; y = t;
#endif
#if GYRO_X_TERS
  x = -x;
#endif
#if GYRO_Y_TERS
  y = -y;
#endif
  return true;
}
static bool mpuAc() { return mpuYaz(0x6B, 0x00) && mpuYaz(0x1C, 0x00) && mpuYaz(0x1A, 0x03); }
static void mpuInit() {
  if (!mpuAc()) return;
  delay(100);
  float sx = 0, sy = 0; int n = 0;
  for (int i = 0; i < 20; i++) { float x, y; if (mpuOku(x, y)) { sx += x; sy += y; n++; } delay(5); }
  if (n == 0) return;
  gx0 = sx / n; gy0 = sy / n;                    // acilistaki tutus = duz (oyun basinda yenilenir)
  ka::hasMpu = true;
}
static void mpuTick() {
  float ax, ay;
  if (!ka::hasMpu) return;
  if (!mpuOku(ax, ay)) {
    i2cToplam++;
    if (++mpuHata > 15) { ka::hasMpu = false; ka::tiltX = 0; ka::tiltY = 0; }    // joystick devralir
    return;
  }
  mpuHata = 0;
  if (ka::tiltZero) {
    ka::tiltZero = false; gxF = 0; gyF = 0;
    gx0 = constrain(ax, -0.7f, 0.7f); gy0 = constrain(ay, -0.7f, 0.7f);
  }
  gxF += (ax - gx0 - gxF) * 0.4f; gyF += (ay - gy0 - gyF) * 0.4f;
  ka::tiltX = yuzde(gxF * 220); ka::tiltY = yuzde(gyF * 220);     // ~27 derece = tam
}

// ------------------------------------------------------------- JOYSTICK
static int jx0 = 2048, jy0 = 2048;
static int ortala(int pin) { long s = 0; for (int i = 0; i < 32; i++) { s += analogRead(pin); delay(1); } return s / 32; }
static int eksen(int pin, int orta) {
  int v = 0;
  for (int i = 0; i < 4; i++) v += analogRead(pin);
  v = v / 4 - orta;
  int aralik = v > 0 ? 4095 - orta : orta;
  int r = constrain(v * 105 / max(aralik, 1), -100, 100);
  return abs(r) < 10 ? 0 : r;
}

// ------------------------------------------------------------- BUZZER
static void buzInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(P_BUZ, 2000, 10);
#else
  ledcSetup(0, 2000, 10); ledcAttachPin(P_BUZ, 0);
#endif
}
static void buz(int f) {                         // 0 = pin LOW, akim yok
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (f > 0) ledcChangeFrequency(P_BUZ, f, 10);
  ledcWrite(P_BUZ, f > 0 ? SES * 1024 / 100 : 0);
#else
  ledcWriteTone(0, f); ledcWrite(0, f > 0 ? SES * 1024 / 100 : 0);
#endif
}

static bool jxVar = false;
static void rekorOku();
void setup() {
  pinMode(P_BUZ, OUTPUT); digitalWrite(P_BUZ, LOW);
  pinMode(P_LEDR, OUTPUT); pinMode(P_LEDG, OUTPUT);
  pinMode(P_A, INPUT_PULLUP); pinMode(P_B, INPUT_PULLUP);
  pinMode(P_START, INPUT_PULLUP); pinMode(P_JOYSW, INPUT_PULLUP);
  Serial.begin(115200);
  delay(150);
  i2cBasla();
  for (int i = 0; i < 10 && !hasOled; i++) { hasOled = i2cVar(OLED) && oledInit(); if (!hasOled) delay(50); }
  mpuInit();
  analogReadResolution(12);
  jx0 = ortala(P_JOYX); jy0 = ortala(P_JOYY);
  // Bosta duran joystick ortada olmali; degilse takili degil say
  jxVar = jx0 > 1000 && jx0 < 3400 && jy0 > 1000 && jy0 < 3400;
  // Acilista kol itiliyse o noktayi orta sanma
  if (abs(jx0 - 2150) > 450) jx0 = 2150;
  if (abs(jy0 - 2150) > 450) jy0 = 2150;
  buzInit(); buz(0);
  prefs.begin("kovboy", false);
  rekorOku();
  Serial.printf("\nKOVBOY ARCADE  OLED:%s  MPU6050:%s  JOYSTICK:%s (%d,%d)\n",
                hasOled ? "var" : "YOK", ka::hasMpu ? "var" : "YOK", jxVar ? "var" : "YOK", jx0, jy0);
  enableLoopWDT();                               // takilirsa kendini yeniden baslatir
}

// ------------------------------------------------------------- SERI TEST KAPISI
// KA?                       durum yaz
// KAG n                     n. oyunu baslat (0..14)
// KAI x y tx ty tuslar      1,5 sn boyunca giris taklidi (tuslar: 1 A, 2 B, 4 START, 8 JOY)
// KAR                       olcumleri sifirla
static uint32_t testSon = 0, kareler = 0, enUzun = 0;
static int tI[5];
static void durum() {
  Serial.printf("KA scr=%d oyun=%d puan=%d can=%d kare=%lu enuzun=%luus i2c=%d oled=%d mpu=%d joy=%d,%d egim=%d,%d tus=%d%d%d%d bellek=%lu\n",
                ka::scr, ka::cur, ka::score, ka::lives, (unsigned long)kareler, (unsigned long)enUzun, i2cToplam, hasOled, ka::hasMpu,
                ka::joyX, ka::joyY, ka::tiltX, ka::tiltY, ka::btnA, ka::btnB, ka::btnS, ka::btnJ, (unsigned long)ESP.getMinFreeHeap());
}
static void rekorOku() {
  for (int i = 0; i < 16; i++) { char k[14]; snprintf(k, sizeof k, "h%d", i); ka::hi[i] = max(0, (int)prefs.getInt(k, 0)); }
}
static void seriTick() {
  static char b[48]; static int n = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c != '\n') { if (n < 47) b[n++] = c; continue; }
    b[n] = 0; n = 0;
    int g = 0;
    if (strncmp(b, "KA?", 3) == 0) durum();
    else if (strncmp(b, "KAR", 3) == 0) { kareler = 0; enUzun = 0; i2cToplam = 0; }
    else if (sscanf(b, "KAG %d", &g) == 1 && g >= 0 && g < ka::NG) { testModu = true; testSon = millis(); ka::cur = g; ka::gInit(g); ka::go(3); }
    else if (sscanf(b, "KAI %d %d %d %d %d", &tI[0], &tI[1], &tI[2], &tI[3], &tI[4]) == 5) { testModu = true; testSon = millis(); }
  }
  if (testModu && millis() - testSon > 1500) { testModu = false; rekorOku(); ka::go(0); }
}

// ------------------------------------------------------------- ANA DONGU
static bool lA = false, lB = false, lS = false, lJ = false;
static void tusTara() {                          // kareler arasindaki kisa basislar da yakalanir
  if (!digitalRead(P_A)) lA = true;
  if (!digitalRead(P_B)) lB = true;
  if (!digitalRead(P_START)) lS = true;
  if (!digitalRead(P_JOYSW)) lJ = true;
}
static void onarim() {                           // saniyede bir
  static int sn = 0; sn++;
  if (i2cHata > 10) { Wire.end(); i2cBasla(); i2cHata = 0; if (!i2cVar(OLED)) hasOled = false; }
  if (!hasOled) hasOled = i2cVar(OLED) && oledInit();
  else if (sn % 5 == 0) oledInit();
  if (!ka::hasMpu && sn % 2 == 0 && mpuAc()) { mpuHata = 0; ka::hasMpu = true; }
}

void loop() {
  static uint32_t son = 0, sonOnarim = 0;
  static int eskiF = 0;
  tusTara();
  uint32_t t0 = millis();
  if (t0 - son < 33) { delay(1); return; }
  son = (t0 - son > 100) ? t0 : son + 33;        // hiz sabit kalsin
  uint32_t u0 = micros();

  seriTick();
  int x = jxVar ? eksen(P_JOYX, jx0) : 0, y = jxVar ? eksen(P_JOYY, jy0) : 0;
#if JOY_XY_DEGIS
  int t = x; x = y; y = t;
#endif
  ka::joyX = JOY_X_TERS ? -x : x;
  ka::joyY = JOY_Y_TERS ? -y : y;
  ka::btnA = lA; ka::btnB = lB; ka::btnS = lS; ka::btnJ = lJ;
  lA = false; lB = false; lS = false; lJ = false;
  mpuTick();
  if (testModu) {
    ka::joyX = constrain(tI[0], -100, 100); ka::joyY = constrain(tI[1], -100, 100);
    ka::tiltX = constrain(tI[2], -100, 100); ka::tiltY = constrain(tI[3], -100, 100);
    ka::btnA = tI[4] & 1; ka::btnB = tI[4] & 2; ka::btnS = tI[4] & 4; ka::btnJ = tI[4] & 8;
  }

  ka::frameTick();

  digitalWrite(P_LEDR, ka::ledR); digitalWrite(P_LEDG, ka::ledG);
  if (ka::sndFreq != eskiF) { eskiF = ka::sndFreq; buz(eskiF); }
  if (hasOled) oledFlush();
  if (t0 - sonOnarim > 1000) { sonOnarim = t0; onarim(); }
  kareler++; enUzun = max(enUzun, (uint32_t)(micros() - u0));
}
