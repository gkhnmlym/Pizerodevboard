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
#define JOY_Y_TERS    0
#define JOY_XY_DEGIS  0
#define GYRO_X_TERS   0
#define GYRO_Y_TERS   0
#define GYRO_XY_DEGIS 0

// ------------------------------------------------------------- PINLER (sema)
const int P_JOYX = 0, P_JOYY = 1, P_START = 2, P_BUZ = 3, P_SDA = 4, P_SCL = 5;
const int P_LEDR = 6, P_LEDG = 7, P_JOYSW = 8, P_B = 9, P_A = 10;
const int OLED = 0x3C, MPU = 0x68;

// ------------------------------------------------------------- oyunlar.h yardimcilari
Preferences prefs;
template <class T> static inline int toInt(T x) { return (int)x; }
static inline int idiv(int a, int b) { return a / b; }
static inline int rnd(int n) { return n > 0 ? (int)(esp_random() % (uint32_t)n) : 0; }
static inline int chr(const char* s, int i) { return (uint8_t)s[i]; }
static void saveHi(int g, int v) {
  char k[14]; snprintf(k, sizeof k, "h%d", g);
  prefs.putInt(k, v);
}
#include "oyunlar.h"

// ------------------------------------------------------------- OLED
static bool hasOled = false;
static bool i2cVar(int a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }

static void oledInit() {
  static const uint8_t c[] = {
    0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x00, 0xA1, 0xC8,
    0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF };
  for (uint8_t b : c) {
    Wire.beginTransmission(OLED); Wire.write((uint8_t)0x00); Wire.write(b); Wire.endTransmission();
  }
}
static void oledFlush() {
  static const uint8_t c[] = {0x21, 0, 127, 0x22, 0, 7};
  Wire.beginTransmission(OLED); Wire.write((uint8_t)0x00); Wire.write(c, sizeof c); Wire.endTransmission();
  for (int i = 0; i < 1024; i += 64) {
    Wire.beginTransmission(OLED); Wire.write((uint8_t)0x40); Wire.write(ka::fb + i, 64); Wire.endTransmission();
  }
}

// ------------------------------------------------------------- MPU6050
static float gx0 = 0, gy0 = 0, gxF = 0, gyF = 0;
static bool mpuOku(float& x, float& y) {
  Wire.beginTransmission(MPU); Wire.write((uint8_t)0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU, 4) != 4) return false;
  int h = Wire.read(); int l = Wire.read(); int16_t ax = (int16_t)((h << 8) | l);
  h = Wire.read(); l = Wire.read(); int16_t ay = (int16_t)((h << 8) | l);
  x = ax / 16384.0f; y = ay / 16384.0f;          // g cinsinden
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
static void mpuInit() {
  if (!i2cVar(MPU)) return;
  Wire.beginTransmission(MPU); Wire.write((uint8_t)0x6B); Wire.write((uint8_t)0x00); Wire.endTransmission();
  delay(100);
  Wire.beginTransmission(MPU); Wire.write((uint8_t)0x1A); Wire.write((uint8_t)0x03); Wire.endTransmission();
  float sx = 0, sy = 0; int n = 0;
  for (int i = 0; i < 20; i++) { float x, y; if (mpuOku(x, y)) { sx += x; sy += y; n++; } delay(5); }
  if (n == 0) return;
  gx0 = sx / n; gy0 = sy / n;                    // acilistaki tutus = duz
  ka::hasMpu = true;
}
static int yuzde(float v) { return constrain((int)v, -100, 100); }

// ------------------------------------------------------------- JOYSTICK
static int jx0 = 2048, jy0 = 2048;
static int ortala(int pin) { long s = 0; for (int i = 0; i < 32; i++) { s += analogRead(pin); delay(1); } return s / 32; }
static int eksen(int pin, int orta) {
  int v = analogRead(pin) - orta;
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
  ledcWriteTone(P_BUZ, f);
#else
  ledcWriteTone(0, f);
#endif
}

static bool jxVar = false;
void setup() {
  pinMode(P_BUZ, OUTPUT); digitalWrite(P_BUZ, LOW);
  pinMode(P_LEDR, OUTPUT); pinMode(P_LEDG, OUTPUT);
  pinMode(P_A, INPUT_PULLUP); pinMode(P_B, INPUT_PULLUP);
  pinMode(P_START, INPUT_PULLUP); pinMode(P_JOYSW, INPUT_PULLUP);
  Serial.begin(115200);
  Wire.begin(P_SDA, P_SCL, 400000);
  delay(150);
  hasOled = i2cVar(OLED);
  if (hasOled) oledInit();
  mpuInit();
  analogReadResolution(12);
  jx0 = ortala(P_JOYX); jy0 = ortala(P_JOYY);
  // Bosta duran joystick ortada olmali; degilse takili degil say
  jxVar = jx0 > 1000 && jx0 < 3400 && jy0 > 1000 && jy0 < 3400;
  buzInit(); buz(0);
  prefs.begin("kovboy", false);
  for (int i = 0; i < 16; i++) { char k[14]; snprintf(k, sizeof k, "h%d", i); ka::hi[i] = prefs.getInt(k, 0); }
  Serial.printf("\nKOVBOY ARCADE  OLED:%s  MPU6050:%s  JOYSTICK:%s (%d,%d)\n",
                hasOled ? "var" : "YOK", ka::hasMpu ? "var" : "YOK", jxVar ? "var" : "YOK", jx0, jy0);
}

void loop() {
  static uint32_t son = 0;
  static int eskiF = 0;
  if (millis() - son < 33) { delay(1); return; }
  son = millis();

  int x = jxVar ? eksen(P_JOYX, jx0) : 0, y = jxVar ? eksen(P_JOYY, jy0) : 0;
#if JOY_XY_DEGIS
  int t = x; x = y; y = t;
#endif
  ka::joyX = JOY_X_TERS ? -x : x;
  ka::joyY = JOY_Y_TERS ? -y : y;
  ka::btnA = !digitalRead(P_A);      ka::btnB = !digitalRead(P_B);
  ka::btnS = !digitalRead(P_START);  ka::btnJ = !digitalRead(P_JOYSW);
  float ax, ay;
  if (ka::hasMpu && mpuOku(ax, ay)) {
    gxF += (ax - gx0 - gxF) * 0.4f; gyF += (ay - gy0 - gyF) * 0.4f;
    ka::tiltX = yuzde(gxF * 220); ka::tiltY = yuzde(gyF * 220);   // ~27 derece = tam
  }

  ka::frameTick();

  digitalWrite(P_LEDR, ka::ledR); digitalWrite(P_LEDG, ka::ledG);
  if (ka::sndFreq != eskiF) { eskiF = ka::sndFreq; buz(eskiF); }
  if (hasOled) oledFlush();
}
