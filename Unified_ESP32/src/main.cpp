/*
  BINARY LOOP v12.0: BUTTON EDITION
  - Two buttons only (no laser)
  - Blue button (D26): FLIP bit / START game
  - Red button (D25): GIVE UP / EXIT
  - Optimized for 0.96" OLED (small text)
  
  Project Architect: Scayar
*/

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>

// ═══════════════════════════════════════════
//                 PIN CONFIG
// ═══════════════════════════════════════════
#define PIN_BTN_BLUE 26    // Blue = FLIP/START
#define PIN_BTN_RED 25     // Red = GIVE UP
#define PIN_OLED_SDA 2
#define PIN_OLED_SCL 15

// ═══════════════════════════════════════════
//                GAME CONFIG
// ═══════════════════════════════════════════
#define SCREEN_W 128
#define SCREEN_H 64
#define MAX_LEVEL 30
#define CURSOR_SPEED 1000  // ms per cursor move
#define DEBOUNCE 120       // button debounce ms

// ═══════════════════════════════════════════
//                 OBJECTS
// ═══════════════════════════════════════════
Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);

// ═══════════════════════════════════════════
//                  STATE
// ═══════════════════════════════════════════
int score = 0;
int level = 1;
unsigned long lastBluePress = 0;
unsigned long lastRedPress = 0;

// ═══════════════════════════════════════════
//              BUTTON FUNCTIONS
// ═══════════════════════════════════════════
bool bluePressedRaw() {
  return digitalRead(PIN_BTN_BLUE) == LOW;
}

bool redPressedRaw() {
  return digitalRead(PIN_BTN_RED) == LOW;
}

// Debounced single press detection
bool bluePressed() {
  if (bluePressedRaw() && (millis() - lastBluePress > DEBOUNCE)) {
    lastBluePress = millis();
    return true;
  }
  return false;
}

bool redPressed() {
  if (redPressedRaw() && (millis() - lastRedPress > DEBOUNCE)) {
    lastRedPress = millis();
    return true;
  }
  return false;
}

// ═══════════════════════════════════════════
//              DRAW HELPERS
// ═══════════════════════════════════════════
void drawTxt(const char* t, int x, int y) {
  oled.setCursor(x, y);
  oled.print(t);
}

void drawTxt(String t, int x, int y) {
  oled.setCursor(x, y);
  oled.print(t);
}

void drawCenter(const char* t, int y) {
  int16_t x1, y1;
  uint16_t w, h;
  oled.getTextBounds(t, 0, 0, &x1, &y1, &w, &h);
  oled.setCursor((SCREEN_W - w) / 2, y);
  oled.print(t);
}

void drawCenter(String t, int y) {
  drawCenter(t.c_str(), y);
}

// ═══════════════════════════════════════════
//              TOKEN GENERATOR
// ═══════════════════════════════════════════
const int SALT = 7919;

String makeToken(int pts, int lvl) {
  unsigned long h = ((unsigned long)pts * SALT + (unsigned long)lvl * 123) % 10000;
  char b[5];
  sprintf(b, "%04lu", h);
  return String(b);
}

// Helper: min function (Arduino doesn't have it)
int minInt(int a, int b) {
  return (a < b) ? a : b;
}

// ═══════════════════════════════════════════
//              LEVEL DATA
// ═══════════════════════════════════════════
struct Level {
  int key;
  int bits;
};

Level getLevel(int n) {
  Level L;
  L.bits = 4 + (n / 6);
  if (L.bits > 8) L.bits = 8;
  
  if (n <= 5) L.key = 3;       // 0011
  else if (n <= 10) L.key = 5; // 0101
  else if (n <= 15) L.key = 7; // 0111
  else if (n <= 20) L.key = 9; // 1001
  else if (n <= 25) L.key = 11;// 1011
  else L.key = 13;             // 1101
  
  return L;
}

String toBin(int val, int bits) {
  String s = "";
  for (int i = bits - 1; i >= 0; i--) {
    s += ((val >> i) & 1) ? "1" : "0";
  }
  return s;
}

// ═══════════════════════════════════════════
//              INTRO ANIMATION
// ═══════════════════════════════════════════
void intro() {
  // Matrix rain
  int cols[16];
  for (int i = 0; i < 16; i++) cols[i] = random(-15, 5);
  
  unsigned long st = millis();
  while (millis() - st < 1500) {
    oled.clearDisplay();
    oled.setTextSize(1);
    for (int i = 0; i < 16; i++) {
      if (cols[i] > 0 && cols[i] < 64) {
        oled.setCursor(i * 8, cols[i]);
        oled.print(random(2) ? "1" : "0");
      }
      cols[i] += 3;
      if (cols[i] > 68) cols[i] = random(-15, -5);
    }
    oled.display();
    delay(40);
  }
  
  // Title
  oled.clearDisplay();
  oled.setTextSize(1);
  drawCenter("BINARY LOOP", 20);
  drawCenter("v12.0", 32);
  oled.display();
  delay(1200);
}

// ═══════════════════════════════════════════
//              IDLE SCREEN
// ═══════════════════════════════════════════
void showIdle() {
  oled.clearDisplay();
  oled.setTextSize(1);
  
  // Header
  drawCenter("BINARY LOOP", 2);
  oled.drawLine(0, 12, 128, 12, SSD1306_WHITE);
  
  // Instructions
  oled.setCursor(0, 18);
  oled.print("XOR Puzzle Game");
  
  oled.setCursor(0, 30);
  oled.print("[BLUE] Start Game");
  
  oled.setCursor(0, 40);
  oled.print("[RED]  Give Up");
  
  // Blink prompt
  if ((millis() / 400) % 2) {
    oled.drawRect(10, 52, 108, 10, SSD1306_WHITE);
    drawCenter("PRESS BLUE", 54);
  }
  
  oled.display();
}

// ═══════════════════════════════════════════
//              PLAY LEVEL
// ═══════════════════════════════════════════
// Returns: 1=WIN, 2=GIVE UP
int playLevel(int lvl) {
  Level L = getLevel(lvl);
  
  String keyStr = toBin(L.key, L.bits);
  int cipher = random(0, 1 << L.bits);
  String cipherStr = toBin(cipher, L.bits);
  int answer = cipher ^ L.key;
  
  String input = "";
  for (int i = 0; i < L.bits; i++) input += "0";
  
  // Show level intro
  oled.clearDisplay();
  oled.setTextSize(1);
  drawCenter("LEVEL " + String(lvl), 15);
  drawCenter("KEY:" + keyStr, 30);
  drawCenter("DECRYPT!", 45);
  oled.display();
  delay(1200);
  
  int cursor = 0;
  unsigned long lastMove = millis();
  
  while (true) {
    // RED = Give up
    if (redPressed()) {
      return 2;
    }
    
    // BLUE = Flip bit
    if (bluePressed()) {
      input[cursor] = (input[cursor] == '0') ? '1' : '0';
    }
    
    // Auto cursor advance
    if (millis() - lastMove > CURSOR_SPEED) {
      cursor = (cursor + 1) % L.bits;
      lastMove = millis();
    }
    
    // Check win
    int inputVal = 0;
    for (int i = 0; i < L.bits; i++) {
      if (input[i] == '1') inputVal |= (1 << (L.bits - 1 - i));
    }
    
    if (inputVal == answer) {
      // Win flash
      oled.invertDisplay(true); delay(80);
      oled.invertDisplay(false); delay(80);
      oled.invertDisplay(true); delay(80);
      oled.invertDisplay(false);
      
      oled.clearDisplay();
      oled.setTextSize(1);
      drawCenter("CORRECT!", 25);
      oled.display();
      delay(600);
      return 1;
    }
    
    // Draw game screen
    oled.clearDisplay();
    oled.setTextSize(1);
    
    // Top bar: Level & Score
    oled.setCursor(0, 0);
    oled.print("L");
    oled.print(lvl);
    
    oled.setCursor(90, 0);
    oled.print("S:");
    oled.print(score);
    
    oled.drawLine(0, 9, 128, 9, SSD1306_WHITE);
    
    // KEY & CIPHER display
    int baseX = 64 - (L.bits * 4);
    
    oled.setCursor(5, 13);
    oled.print("K:");
    oled.setCursor(baseX, 13);
    oled.print(keyStr);
    
    oled.setCursor(5, 23);
    oled.print("C:");
    oled.setCursor(baseX, 23);
    oled.print(cipherStr);
    
    oled.drawLine(0, 32, 128, 32, SSD1306_WHITE);
    
    // Input display with cursor
    int inputX = 64 - (L.bits * 5);
    for (int i = 0; i < L.bits; i++) {
      int px = inputX + i * 10;
      oled.setCursor(px, 38);
      oled.print(input[i]);
      
      // Cursor indicator
      if (i == cursor) {
        oled.drawRect(px - 1, 36, 8, 12, SSD1306_WHITE);
      }
    }
    
    // Bottom: Instructions
    oled.setCursor(0, 54);
    oled.print("BLUE=Flip RED=Quit");
    
    // Show if blue is pressed (feedback)
    if (bluePressedRaw()) {
      oled.fillRect(0, 54, 4, 8, SSD1306_WHITE);
    }
    
    oled.display();
    delay(15);
  }
}

// ═══════════════════════════════════════════
//              TOKEN SCREEN
// ═══════════════════════════════════════════
void showToken(String token) {
  Serial.println("\n=== TOKEN SCREEN ===");
  Serial.printf("Token: %s\n", token.c_str());
  Serial.println("Waiting for BLUE button to start new game...\n");
  
  // Show token and wait for blue button
  while (true) {
    oled.clearDisplay();
    oled.setTextSize(1);
    
    // Header
    drawCenter("GAME OVER", 2);
    oled.drawLine(0, 11, 128, 11, SSD1306_WHITE);
    
    // Score & Level
    oled.setCursor(5, 15);
    oled.print("Score: ");
    oled.print(score);
    
    oled.setCursor(5, 25);
    oled.print("Level: ");
    oled.print(minInt(level, MAX_LEVEL));
    
    // Token box (larger)
    oled.drawRect(15, 35, 98, 16, SSD1306_WHITE);
    oled.setCursor(50, 40);
    oled.print(token);
    
    // Instruction - Blinking (clear message)
    if ((millis() / 500) % 2) {
      oled.setCursor(5, 54);
      oled.print("PRESS BLUE");
      oled.setCursor(5, 60);
      oled.print("FOR NEW GAME");
    } else {
      oled.setCursor(5, 54);
      oled.print("Click BLUE");
      oled.setCursor(5, 60);
      oled.print("to continue");
    }
    
    oled.display();
    
    // Check for blue button (start new game)
    if (bluePressed()) {
      Serial.println("BLUE pressed - Starting new game!");
      delay(200);
      return; // Exit to start new game
    }
    
    // Red button does nothing here (just ignore)
    if (redPressed()) {
      Serial.println("RED pressed - Ignored (wait for BLUE)");
      delay(200);
    }
    
    delay(50);
  }
}

// ═══════════════════════════════════════════
//                 SETUP
// ═══════════════════════════════════════════
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== BINARY LOOP v12.0 ===");
  Serial.println("Button Edition - No Laser\n");
  
  // Seed random with analog noise for true randomness
  randomSeed(analogRead(0) + millis());
  
  // Buttons with internal pullup
  pinMode(PIN_BTN_BLUE, INPUT_PULLUP);
  pinMode(PIN_BTN_RED, INPUT_PULLUP);
  
  Serial.printf("Blue Button: GPIO%d\n", PIN_BTN_BLUE);
  Serial.printf("Red Button: GPIO%d\n", PIN_BTN_RED);
  
  // OLED init
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED FAIL!");
    while (1) delay(100);
  }
  
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  Serial.println("OLED: OK\n");
  
  // Intro
  intro();
  
  Serial.println("System Ready!");
  Serial.println("Press BLUE to start game\n");
}

// ═══════════════════════════════════════════
//                 LOOP
// ═══════════════════════════════════════════
void loop() {
  showIdle();
  
  // Wait for blue button to start game
  if (bluePressed()) {
    Serial.println("\n>>> GAME START! <<<\n");
    delay(200);
    
    score = 0;
    level = 1;
    
    // Game loop
    while (level <= MAX_LEVEL) {
      Serial.printf("Level %d\n", level);
      
      int result = playLevel(level);
      
      if (result == 1) {
        // Won level
        score += level * 100;
        level++;
        Serial.printf("PASS! Score: %d\n", score);
      } else {
        // Gave up (RED button pressed)
        Serial.println("GIVE UP pressed");
        break;
      }
    }
    
    // Game over - show token and wait for BLUE to start new game
    String tok = makeToken(score, minInt(level, MAX_LEVEL));
    Serial.printf("\nGAME OVER - Score: %d, Token: %s\n", score, tok.c_str());
    Serial.println("Waiting for next player (BLUE button)...\n");
    
    showToken(tok);
    
    // After showToken returns (BLUE was pressed), loop will restart
    // and wait for BLUE again before starting new game
  }
  
  delay(30);
}
