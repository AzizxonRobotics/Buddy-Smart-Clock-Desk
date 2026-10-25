# Buddy ST7735S Clock

ESP32, ST7735S TFT displey va TTP223 sensor asosidagi kichik aqlli soat. Displey odatiy holatda robot ko‘zlari hamda turli emotsiyalarni ko‘rsatadi. Sensor bosilganda Wi‑Fi orqali NTP serverdan olingan vaqt va sana ekranga chiqariladi.

## Imkoniyatlar

- Robot ko‘zlari: normal, miltillash, chapga/o‘ngga qarash.
- Emotsiyalar: xursand, xafa, jahldor, hayratlangan, uyquchan va sevgi ifodasi.
- TTP223 sensor orqali robot ko‘zlari va soat rejimlari o‘rtasida almashish.
- Wi‑Fi orqali NTP vaqtini sinxronlash.
- Toshkent vaqti (UTC+5).
- Ekran miltillashini kamaytiruvchi qisman yangilash: har sekundda faqat vaqt va sana qayta chiziladi.
- TFT `LED/BL` pini mikrokontrollerga ulangan bo‘lsa, PWM orqali orqa yoritish yorqinligini boshqarish imkoniyati.

## Kerakli qismlar

- ESP32 asosidagi plata
- ST7735S, 160 × 128 rangli TFT displey
- TTP223 sig‘imli sensor
- Ulanish simlari

## Ulanishlar

Quyidagi pinlar `Buddy_ST7735S_Clock.ino` faylida sozlangan:

| ST7735S  | ESP32  |
| BLK      | 3.3V   |
| CS       | GPIO 7 |
| RST      | GPIO 2 |
| DC/A0    | GPIO 3 |
| MOSI/SDA | GPIO 6 |
| SCLK/SCL | GPIO 4 |
| VCC      | 3.3V   |
| GND      | GND    |

| TTP223   | ESP32  |
| OUT      | GPIO 5 |
| GND      | GND    |
| VCC      | 3.3V   |

> Pinlar ESP32 plataning turiga qarab farq qilishi mumkin. Agar sizning platangizda ushbu GPIO pinlar mavjud bo‘lmasa, `.ino` faylidagi `#define` qiymatlarini o‘zgartiring.

### Yorqinlikni boshqarish

Agar TFT modulidagi `LED` yoki `BL` pini bo‘sh bo‘lsa, uni PWM qo‘llab-quvvatlaydigan bo‘sh ESP32 GPIO piniga ulang. So‘ng sketchda pin raqamini kiriting:

```cpp
#define TFT_BACKLIGHT_PIN 10
#define TFT_BACKLIGHT_LEVEL 255  // 0...255
```

`LED/BL` pini bevosita `VCC` ga ulangan bo‘lsa, `TFT_BACKLIGHT_PIN` qiymatini `-1` holida qoldiring. Bunday modulda yorqinlik apparat tomonidan belgilanadi.

## Kerakli kutubxonalar

Arduino IDE Library Manager orqali quyidagilarni o‘rnating:

- **Adafruit GFX Library**
- **Adafruit ST7735 and ST7789 Library**
- **Adafruit BusIO**

Shuningdek, Arduino IDE Board Manager orqali ESP32 platformasini o‘rnating va o‘z platangizni tanlang.

## Ishga tushirish

1. Ushbu repozitoriyni yuklab oling yoki klonlang.
2. `Buddy_ST7735S_Clock.ino` faylini Arduino IDE’da oching.
3. Wi‑Fi nomi va parolini kiriting:

   ```cpp
   const char* WIFI_SSID     = "WiFi_nomingiz";
   const char* WIFI_PASSWORD = "WiFi_parolingiz";
   ```

4. Zarur bo‘lsa, pinlar va `TFT_BACKLIGHT_PIN` qiymatini o‘z ulanishingizga moslang.
5. Arduino IDE’dan ESP32 platangiz va portini tanlang.
6. Sketchni kompilyatsiya qilib, plataga yuklang.

Qurilma yoqilgach Wi‑Fi tarmoqqa ulanadi va vaqtni NTP serverlaridan oladi. Sensorning har bir bosilishi robot ko‘zlari va soat rejimlarini almashtiradi.

## Xavfsizlik eslatmasi

Wi‑Fi parolini ochiq GitHub repozitoriysiga yuklamang. Koddagi haqiqiy `WIFI_SSID` va `WIFI_PASSWORD` qiymatlarini o‘zingizning ma’lumotlaringiz bilan almashtiring, yoki commit qilishdan avval namuna qiymatlaridan foydalaning.

## Litsenziya

Ushbu loyiha uchun litsenziya hali belgilanmagan. Agar boshqalar foydalanishi yoki o‘zgartirishi uchun ruxsat bermoqchi bo‘lsangiz, masalan, MIT litsenziyasini qo‘shishingiz mumkin.
