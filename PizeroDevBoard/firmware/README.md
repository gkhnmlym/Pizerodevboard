# Kovboy Arcade yazılımı

- `KovboyArcade/`: karta yüklenecek Arduino projesi (`oyunlar.h` oyunlar, `.ino` kart sürücüsü)
- `simulasyon/kovboy-arcade-simulasyon.html`: çift tıkla, tarayıcıda oyna
- `oyunlar.h` değişince simülasyonu yenile: `node firmware/simulasyon/derle.mjs`

## Önce: OLED lehim köprüleri (JP1, JP2)

Kartın arka yüzündeki JP1 ve JP2 **açık** gelir. Köprülenmeden OLED'e güç gitmez.
Modülün üzerindeki pin sırasına bak, her jumper'da orta pedi yalnızca **bir** yana lehimle:

| OLED modülünün sırası | JP1 (orta ped) | JP2 (orta ped) |
|---|---|---|
| GND, VCC, SCL, SDA | GND tarafı | 3V3 tarafı |
| VCC, GND, SCL, SDA | 3V3 tarafı | GND tarafı |

Bir jumper'ın üç pedini birden birleştirme: 3V3 ile GND kısa devre olur.

## FTDI bağlantısı (J2)

J2 arka yüzdedir. **Kare ped 1 numara (GND)**, diğerleri sırayla gider.

FTDI **3.3V** konumunda olmalı. Kartı USB-C'den besle.

| J2 | Kart | FTDI |
|---|---|---|
| 1 | GND | GND |
| 2 | 3V3 | **bağlama** |
| 3 | TX | RX |
| 4 | RX | TX |
| 5 | EN | boş (RESET butonu aynı işi yapar) |
| 6 | BOOT | boş (B butonu aynı işi yapar) |

## Arduino IDE

1. Boards Manager'dan **esp32 (Espressif Systems)** paketini kur.
2. `KovboyArcade/KovboyArcade.ino` dosyasını aç. Ek kütüphane gerekmez.
3. Kart: **ESP32C3 Dev Module**, USB CDC On Boot: **Disabled**, Flash Mode: **DIO**, Upload Speed: **115200**. FTDI'ın COM portunu seç.
4. **B'yi basılı tut**, **RESET'e bas bırak**, sonra **B'yi bırak**. Kart yükleme modundadır.
5. **Upload**'a bas. Bitince **RESET**'e bas, oyun açılır.

`Failed to connect` hatasında 4. adımı tekrarla, TX/RX'in çapraz bağlı olduğuna bak.

## İlk açılış

Kartı açarken **düz ve hareketsiz tut**, joystick'e dokunma: gyro ve joystick o anda ortalanır.
Sonra menünün sonundaki **DONANIM TESTI**'ni aç. Bir yön tersse `.ino` başındaki `JOY_..._TERS` veya
`GYRO_..._TERS` değerini 1 yap, eksenler yer değiştirmişse `..._XY_DEGIS` değerini 1 yap.
