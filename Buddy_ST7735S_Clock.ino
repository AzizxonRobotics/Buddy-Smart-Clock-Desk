#include <WiFi.h>
#include <time.h>
#include <string.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>

// ==========================================
// 1. PINLAR VA APPARATURANING SOZLAMALARI
// ==========================================
#define TFT_CS        7
#define TFT_RST       2
#define TFT_DC        3
#define TFT_MOSI      6  // SDA
#define TFT_SCLK      4  // SCL
#define TOUCH_PIN     5  // TTP223 Sensor pini

// TFT modulining LED/BL pini ESP32 GPIO piniga ulangan bo'lsa, shu yerga
// pin raqamini yozing. LED/BL VCC ga ulangan modullarda -1 holicha qoldiring.
#define TFT_BACKLIGHT_PIN -1
#define TFT_BACKLIGHT_LEVEL 255  // 0...255, maksimal yorqinlik

// ST7735 Ob'ektini yaratish
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_MOSI, TFT_SCLK, TFT_RST);

// Wi-Fi va NTP vaqt serveri
const char* WIFI_SSID     = "WiFi_nomingiz";
const char* WIFI_PASSWORD = "WiFi_parolingiz";

const char* ntpServer1         = "pool.ntp.org";
const char* ntpServer2         = "time.nist.gov";
const char* ntpServer3         = "time.google.com";
const long  gmtOffset_sec      = 5 * 3600; // O'zbekiston GMT +5 soat
const int   daylightOffset_sec = 0;

// Ranglar (16-bit RGB565)
#define COLOR_BLACK   ST7735_BLACK
#define COLOR_WHITE   ST7735_WHITE
#define COLOR_EYE     0x07FF // Zangori (Cyan)
#define COLOR_CLOCK   0xFFE0 // Sariq (Yellow)
#define COLOR_ACCENT  0xF81F // Pushti (Magenta)

// Ish rejimlari
enum DisplayMode { ROBOT_EYES, CLOCK_MODE };
enum EyeExpression {
  EYES_NORMAL,
  EYES_BLINK,
  EYES_LOOK_LEFT,
  EYES_LOOK_RIGHT,
  EYES_HAPPY,
  EYES_SAD,
  EYES_ANGRY,
  EYES_SURPRISED,
  EYES_SLEEPY,
  EYES_LOVE
};
DisplayMode currentMode = ROBOT_EYES;

unsigned long lastAnimationTime = 0;
unsigned long lastTouchTime     = 0;
bool lastTouchState             = LOW;
EyeExpression eyeState          = EYES_NORMAL;
bool eyesScreenActive           = false;
bool clockLayoutDrawn           = false;
bool waitingForTimeShown        = false;
char previousTime[9]            = "";
char previousDate[11]           = "";

// ==========================================
// 2. DISPLEY FUNKSIYALARI
// ==========================================

void setBacklight(uint8_t level) {
#if TFT_BACKLIGHT_PIN >= 0
  pinMode(TFT_BACKLIGHT_PIN, OUTPUT);
  analogWrite(TFT_BACKLIGHT_PIN, level);
#endif
}

void drawHeart(int centerX, int centerY, uint16_t color) {
  tft.fillCircle(centerX - 7, centerY - 5, 7, color);
  tft.fillCircle(centerX + 7, centerY - 5, 7, color);
  tft.fillTriangle(centerX - 14, centerY - 3,
                   centerX + 14, centerY - 3,
                   centerX, centerY + 16, color);
}

// Robot ko'zlarini chizish (160x128 o'lcham uchun)
void drawEyes(int eyeType) {
  // Birinchi marta yoki soat rejimidan o'tganda fonni tozalaymiz.
  // Keyingi animatsiyada esa faqat ko'zlar joylashgan qism yangilanadi.
  if (!eyesScreenActive) {
    tft.fillScreen(COLOR_BLACK);
    eyesScreenActive = true;
  } else {
    tft.fillRect(16, 40, 128, 53, COLOR_BLACK);
  }
  clockLayoutDrawn = false;
  waitingForTimeShown = false;
  
  int eyeWidth  = 36;
  int eyeHeight = 48;
  int eyeY      = (128 - eyeHeight) / 2;
  int leftEyeX  = 28;
  int rightEyeX = 96;
  int cornerRad = 10;

  switch (eyeType) {
    case EYES_NORMAL: // Normal ko'zlar
      tft.fillRoundRect(leftEyeX, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      tft.fillRoundRect(rightEyeX, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      break;

    case EYES_BLINK: // Miltillash
      tft.fillRoundRect(leftEyeX, eyeY + 20, eyeWidth, 6, 3, COLOR_EYE);
      tft.fillRoundRect(rightEyeX, eyeY + 20, eyeWidth, 6, 3, COLOR_EYE);
      break;

    case EYES_LOOK_LEFT: // Chapga qarash
      tft.fillRoundRect(leftEyeX - 12, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      tft.fillRoundRect(rightEyeX - 12, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      break;

    case EYES_LOOK_RIGHT: // O'ngga qarash
      tft.fillRoundRect(leftEyeX + 12, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      tft.fillRoundRect(rightEyeX + 12, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      break;

    case EYES_HAPPY: // Xursand
      tft.fillCircle(leftEyeX + 18, eyeY + 24, 20, COLOR_EYE);
      tft.fillCircle(rightEyeX + 18, eyeY + 24, 20, COLOR_EYE);
      tft.fillCircle(leftEyeX + 18, eyeY + 32, 20, COLOR_BLACK);
      tft.fillCircle(rightEyeX + 18, eyeY + 32, 20, COLOR_BLACK);
      break;

    case EYES_SAD: // Xafa, pastga egilgan ko'zlar
      tft.fillRoundRect(leftEyeX, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      tft.fillRoundRect(rightEyeX, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      tft.fillTriangle(leftEyeX, eyeY, leftEyeX + eyeWidth, eyeY,
                       leftEyeX + eyeWidth, eyeY + 14, COLOR_BLACK);
      tft.fillTriangle(rightEyeX, eyeY, rightEyeX + eyeWidth, eyeY,
                       rightEyeX, eyeY + 14, COLOR_BLACK);
      break;

    case EYES_ANGRY: // Jahldor, ichkariga qiyalashgan ko'zlar
      tft.fillRoundRect(leftEyeX, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      tft.fillRoundRect(rightEyeX, eyeY, eyeWidth, eyeHeight, cornerRad, COLOR_EYE);
      tft.fillTriangle(leftEyeX, eyeY, leftEyeX + eyeWidth, eyeY,
                       leftEyeX, eyeY + 14, COLOR_BLACK);
      tft.fillTriangle(rightEyeX, eyeY, rightEyeX + eyeWidth, eyeY,
                       rightEyeX + eyeWidth, eyeY + 14, COLOR_BLACK);
      break;

    case EYES_SURPRISED: // Hayratlangan
      tft.fillCircle(leftEyeX + 18, eyeY + 24, 22, COLOR_EYE);
      tft.fillCircle(rightEyeX + 18, eyeY + 24, 22, COLOR_EYE);
      break;

    case EYES_SLEEPY: // Uyquchan
      tft.fillRoundRect(leftEyeX, eyeY + 18, eyeWidth, 10, 5, COLOR_EYE);
      tft.fillRoundRect(rightEyeX, eyeY + 18, eyeWidth, 10, 5, COLOR_EYE);
      break;

    case EYES_LOVE: // Sevgi ifodasi
      drawHeart(leftEyeX + 18, eyeY + 28, ST7735_RED);
      drawHeart(rightEyeX + 18, eyeY + 28, ST7735_RED);
      break;
  }
}

// Soat rejimini chiqarish
void drawClock() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    if (!waitingForTimeShown) {
      tft.fillScreen(COLOR_BLACK);
      tft.setTextSize(1);
      tft.setTextColor(COLOR_WHITE);
      tft.setCursor(20, 55);
      tft.println("Vaqt olinmoqda...");
      waitingForTimeShown = true;
    }
    return;
  }

  char timeStr[9];  // HH:MM:SS
  char dateStr[11]; // YYYY-MM-DD
  strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);
  strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", &timeinfo);

  if (!clockLayoutDrawn) {
    tft.fillScreen(COLOR_BLACK);
    eyesScreenActive = false;
    waitingForTimeShown = false;

    // Sarlavha faqat rejimga kirilganda bir marta chiziladi.
    tft.setTextSize(1);
    tft.setTextColor(COLOR_ACCENT);
    tft.setCursor(45, 10);
    tft.println("SMART CLOCK");
    tft.drawFastHLine(10, 24, 140, COLOR_ACCENT);
    clockLayoutDrawn = true;
    previousTime[0] = '\0';
    previousDate[0] = '\0';
  }

  // Har sekundda faqat o'zgargan yozuvlarning maydoni yangilanadi.
  if (strcmp(timeStr, previousTime) != 0) {
    tft.setTextSize(2);
    tft.setTextColor(COLOR_CLOCK, COLOR_BLACK);
    tft.setCursor(32, 45);
    tft.print(timeStr);
    strcpy(previousTime, timeStr);
  }

  if (strcmp(dateStr, previousDate) != 0) {
    tft.setTextSize(1);
    tft.setTextColor(COLOR_WHITE, COLOR_BLACK);
    tft.setCursor(50, 85);
    tft.print(dateStr);
    strcpy(previousDate, dateStr);
  }
}
// ==========================================
// 3. SETUP
// ==========================================
void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);
  setBacklight(TFT_BACKLIGHT_LEVEL);

  tft.initR(INITR_BLACKTAB); 
  tft.setRotation(1);
  tft.fillScreen(COLOR_BLACK);

  tft.setTextSize(1);
  tft.setTextColor(COLOR_WHITE);
  tft.setCursor(10, 40);
  tft.println("Wi-Fi ulanmoqda...");

  // Wi-Fi ga ulanish
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int timeout = 0;
  
  while (WiFi.status() != WL_CONNECTED && timeout < 30) {
    delay(500);
    Serial.print(".");
    timeout++;
  }

  tft.fillScreen(COLOR_BLACK);
  tft.setCursor(10, 40);

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi ulandi!");
    tft.println("Wi-Fi Ulandi!");
    tft.setCursor(10, 55);
    tft.println("Vaqt sinxronlanmoqda...");
    
    // 3 ta NTP server orqali vaqtni sinxronlash
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer1, ntpServer2, ntpServer3);
    
    // Vaqt olinmaguncha kutish (maksimal 10 sekund)
    struct tm timeinfo;
    int retry = 0;
    while (!getLocalTime(&timeinfo) && retry < 20) {
      delay(500);
      retry++;
    }
  } else {
    Serial.println("\nWi-Fi xatosi!");
    tft.setTextColor(ST7735_RED);
    tft.println("Wi-Fi xatosi!");
    tft.setCursor(10, 55);
    tft.println("Parolni tekshiring!");
    delay(3000);
  }

  delay(1000);
  randomSeed(micros());
  drawEyes(EYES_NORMAL);
}

// ==========================================
// 4. MAIN LOOP
// ==========================================
void loop() {
  // Touch sensor holati
  bool currentTouchState = digitalRead(TOUCH_PIN);
  if (currentTouchState == HIGH && lastTouchState == LOW && (millis() - lastTouchTime > 300)) {
    lastTouchTime = millis();
    
    if (currentMode == ROBOT_EYES) {
      drawEyes(EYES_HAPPY);
      delay(800);
      currentMode = CLOCK_MODE;
      drawClock();
    } else {
      currentMode = ROBOT_EYES;
      eyeState = EYES_NORMAL;
      drawEyes(EYES_NORMAL);
    }
  }
  lastTouchState = currentTouchState;

  // Displey yangilanishi
  if (currentMode == ROBOT_EYES) {
    if (millis() - lastAnimationTime > 2500) {
      lastAnimationTime = millis();
      int randVal = random(0, 16);
      
      if (randVal < 5)       eyeState = EYES_NORMAL;
      else if (randVal < 7)  eyeState = EYES_BLINK;
      else if (randVal == 7) eyeState = EYES_LOOK_LEFT;
      else if (randVal == 8) eyeState = EYES_LOOK_RIGHT;
      else if (randVal == 9) eyeState = EYES_HAPPY;
      else if (randVal == 10) eyeState = EYES_SAD;
      else if (randVal == 11) eyeState = EYES_ANGRY;
      else if (randVal == 12) eyeState = EYES_SURPRISED;
      else if (randVal == 13) eyeState = EYES_SLEEPY;
      else                    eyeState = EYES_LOVE;

      drawEyes(eyeState);

      if (eyeState == EYES_BLINK) { // Miltillashdan keyin tezda qaytarish
        delay(150);
        drawEyes(EYES_NORMAL);
      }
    }
  } else if (currentMode == CLOCK_MODE) {
    if (millis() - lastAnimationTime > 1000) {
      lastAnimationTime = millis();
      drawClock();
    }
  }
}
