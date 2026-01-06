#include <Adafruit_GFX.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>


/*
  BINARY LOOP v10.0: OFFLINE ACADEMY EDITION
  - No WiFi / No Server (Laptop runs Server)
  - Fixed Keys for Teacher Answer Sheet
  - Matrix Intro & Smart Queue Flow
*/

// --- PINS ---
#define PIN_SENSOR 26
#define PIN_NEOPIXEL 27
#define PIN_BUTTON 12
#define PIN_OLED_SDA 32
#define PIN_OLED_SCL 33

// --- CONFIG ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define NUM_PIXELS 1
#define MAX_LEVEL 30

// --- OBJECTS ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_NeoPixel strip(NUM_PIXELS, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

// --- STATE ---
int score = 0;
int currentLevel = 1;
bool lastSensorState = false;

// --- UTILS ---
void setRGB(uint8_t r, uint8_t g, uint8_t b) {
  strip.setPixelColor(0, strip.Color(r, g, b));
  strip.show();
}

bool readSensor() { return digitalRead(PIN_SENSOR) == HIGH; }
bool isButtonPressed() { return digitalRead(PIN_BUTTON) == LOW; }

void drawText(String text, int x, int y, int size = 1) {
  display.setTextSize(size);
  display.setCursor(x, y);
  display.print(text);
}

void drawCenter(String text, int y, int size = 1) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_WIDTH - w) / 2, y);
  display.print(text);
}

// --- VISUAL FX ---
void matrixIntro() {
  display.clearDisplay();
  int columns[16];
  for (int i = 0; i < 16; i++)
    columns[i] = random(-20, 0);

  unsigned long start = millis();
  while (millis() - start < 4000) {
    display.fillRect(0, 0, 128, 64, SSD1306_BLACK);

    for (int i = 0; i < 16; i++) {
      int x = i * 8;
      int y = columns[i];
      if (y > 0 && y < 64) {
        display.setTextSize(1);
        display.setCursor(x, y);
        display.write(random(0, 2) ? '1' : '0');
      }
      columns[i] += 4;
      if (columns[i] > 70)
        columns[i] = random(-20, -5);
    }
    display.display();
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  drawCenter("BINARY", 20, 2);
  drawCenter("LOOP", 40, 2);
  display.display();
  delay(2000);
}

// --- TOKEN ---
const int SHARED_SALT = 7919;

String generateToken(int points, int lvl) {
  unsigned long hash = (points * SHARED_SALT + lvl * 123) % 10000;
  char buf[5];
  sprintf(buf, "%04lu", hash);
  return String(buf);
}

// --- GAME LOGIC ---
struct LevelData {
  int key;
  int bits;
};

LevelData getLevelData(int lvl) {
  LevelData d;
  d.bits = 4 + (lvl / 6);
  if (d.bits > 8)
    d.bits = 8;

  // FIXED KEYS for Answer Sheet
  if (lvl <= 5)
    d.key = 3; // 0011
  else if (lvl <= 10)
    d.key = 5; // 0101
  else if (lvl <= 15)
    d.key = 7; // 0111
  else if (lvl <= 20)
    d.key = 9; // 1001
  else if (lvl <= 25)
    d.key = 11; // 1011
  else
    d.key = 13; // 1101

  return d;
}

int playLoop(int lvl) {
  LevelData d = getLevelData(lvl);

  String binaryKey = "";
  for (int i = d.bits - 1; i >= 0; i--)
    binaryKey += ((d.key >> i) & 1) ? "1" : "0";
  int cipherVal = random(0, (1 << d.bits));
  String cipherStr = "";
  for (int i = d.bits - 1; i >= 0; i--)
    cipherStr += ((cipherVal >> i) & 1) ? "1" : "0";
  int plainVal = cipherVal ^ d.key;

  String current = "";
  for (int i = 0; i < d.bits; i++)
    current += "0";

  display.clearDisplay();
  drawCenter("LEVEL " + String(lvl), 10, 2);
  drawCenter("KEY: " + binaryKey, 35, 1);
  display.display();
  delay(1500);

  int cursor = 0;
  unsigned long lastMove = millis();
  bool redraw = true;

  while (true) {
    if (isButtonPressed())
      return 2;

    if (millis() - lastMove > 1000) {
      cursor++;
      if (cursor >= d.bits)
        cursor = 0;
      lastMove = millis();
      redraw = true;
    }

    bool blocked = readSensor();
    if (blocked != lastSensorState) {
      if (blocked) {
        setRGB(255, 200, 0);
        current[cursor] = (current[cursor] == '0' ? '1' : '0');
        redraw = true;
      } else
        setRGB(0, 0, 0);
      delay(30);
    }
    lastSensorState = blocked;

    int currentVal = 0;
    for (int i = 0; i < d.bits; i++)
      if (current[i] == '1')
        currentVal |= (1 << (d.bits - 1 - i));

    if (currentVal == plainVal) {
      setRGB(0, 255, 0);
      display.invertDisplay(true);
      delay(100);
      display.invertDisplay(false);
      return 1;
    }

    if (redraw) {
      display.clearDisplay();
      drawText("L" + String(lvl), 0, 0, 1);
      String sStr = String(score);
      int16_t x, y;
      uint16_t w, h;
      display.getTextBounds(sStr, 0, 0, &x, &y, &w, &h);
      drawText(sStr, 128 - w, 0, 1);
      display.drawLine(0, 9, 128, 9, SSD1306_WHITE);

      int startX = 64 - (d.bits * 6);
      drawText("K:" + binaryKey, startX - 10, 15, 1);
      drawText("C:" + cipherStr, startX - 10, 25, 1);

      for (int i = 0; i < d.bits; i++) {
        int px = startX + i * 12;
        display.setCursor(px, 42);
        display.setTextSize(1);
        display.print(current[i]);
        if (i == cursor) {
          display.drawRect(px - 2, 40, 9, 11, SSD1306_WHITE);
          if (blocked)
            display.fillRect(px - 2, 52, 9, 2, SSD1306_WHITE);
        }
      }
      drawCenter("INPUT = C XOR K", 55, 1);
      display.display();
      redraw = false;
    }
  }
}

void showTokenScreen(String token) {
  setRGB(0, 0, 0);
  while (!isButtonPressed()) {
    display.clearDisplay();
    drawCenter("GAME OVER", 5, 2);
    drawCenter("TOKEN:", 30, 1);
    drawCenter(token, 40, 2);
    if ((millis() / 500) % 2 == 0) {
      display.setTextSize(1);
      display.setCursor(10, 58);
      display.print("PRESS BTN TO RESET");
    }
    display.display();
    delay(100);
  }
  display.clearDisplay();
  drawCenter("RESETTING...", 30, 1);
  display.display();
  delay(1000);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SENSOR, INPUT_PULLUP);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    for (;;)
      ;
  strip.begin();
  strip.setBrightness(80);

  matrixIntro();

  // No WiFi or Server Init
  display.clearDisplay();
  drawCenter("OFFLINE MODE", 25, 1);
  drawCenter("READY", 40, 1);
  display.display();
  delay(1000);
}

void loop() {
  if (readSensor()) {
    delay(500);
    score = 0;
    currentLevel = 1;
    while (currentLevel <= MAX_LEVEL) {
      int r = playLoop(currentLevel);
      if (r == 1) {
        score += currentLevel * 100;
        currentLevel++;
      } else if (r == 2)
        break;
    }
    String t = generateToken(score, currentLevel > MAX_LEVEL ? MAX_LEVEL
                                                             : currentLevel);
    showTokenScreen(t);
  } else {
    display.clearDisplay();
    drawCenter("BINARY LOOP", 15, 1);
    if ((millis() / 1000) % 2 == 0)
      drawCenter("HOLD TO HACK", 45, 1);
    if (readSensor())
      display.drawPixel(0, 0, SSD1306_WHITE);
    display.display();
  }
}
