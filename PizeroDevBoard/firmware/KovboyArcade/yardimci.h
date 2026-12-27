// oyunlar.h icin kucuk yardimcilar (.ino disinda: Arduino sablon fonksiyonlarin bildirimini bozuyor)
#pragma once
#include <Arduino.h>

template <class T> static inline int toInt(T x) { return (int)x; }
static inline int idiv(int a, int b) { return a / b; }
static inline int rnd(int n) { return n > 0 ? (int)(esp_random() % (uint32_t)n) : 0; }
static inline int chr(const char* s, int i) { return (uint8_t)s[i]; }
