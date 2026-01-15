/*
  BINARY LOOP v11.2: OFFLINE ACADEMY EDITION
  - Fixed for your exact wiring
  - OLED: SDA→D2, SCK→D15
  - Sensor: OUT→D35
  
  Project Architect: Scayar
*/

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <Wire.h>

// --- PINS (YOUR WIRING) ---
#define PIN_SENSOR 35      // Laser Receiver OUT → D35
#define PIN_BUTTON 12      // Button → D12 (to GND when pressed)
#define PIN_OLED_SDA 2     // OLED SDA → D2
#define PIN_OLED_SCL 15    // OLED SCK → D15

// --- SENSOR CONFIG ---
// Most laser receivers output HIGH when beam is received (clear)
// and LOW when beam is blocked
// If your sensor is opposite, change this to true
#define SENSOR_BLOCKED_IS_LOW true

// Analog threshold - adjust based on your readings
#define SENSOR_THRESHOLD 1500

// --- CONFIG ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define MAX_LEVEL 30
#define DEBOUNCE_TIME 150   // ms
#define CURSOR_SPEED 1200   // ms

// --- OBJECTS ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- STATE ---
int score = 0;
int currentLevel = 1;
int sensorRawValue = 0;
int sensorBaseline = 2048;  // Will be calibrated
bool lastSensorState = false;
unsigned long lastTriggerTime = 0;

// --- FUNCTIONS ---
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

// Read sensor and determine if blocked
bool isSensorBlocked() {
  sensorRawValue = analogRead(PIN_SENSOR);
  
  if (SENSOR_BLOCKED_IS_LOW) {
    // Beam blocked = LOW reading (less light)
    return sensorRawValue < (sensorBaseline - 500);
  } else {
    // Beam blocked = HIGH reading
    return sensorRawValue > (sensorBaseline + 500);
  }
}

// Check for rising edge (beam just got blocked)
bool detectBeamBreak() {
  bool currentState = isSensorBlocked();
  bool triggered = false;
  
  if (currentState && !lastSensorState) {
    if (millis() - lastTriggerTime > DEBOUNCE_TIME) {
      triggered = true;
      lastTriggerTime = millis();
    }
  }
  
  lastSensorState = currentState;
  return triggered;
}

bool isButtonPressed() {
  return digitalRead(PIN_BUTTON) == LOW;
}

// --- CALIBRATION ---
void calibrateSensor() {
  Serial.println("\n=== SENSOR CALIBRATION ===");
  Serial.println("Keep laser beam CLEAR (not blocked)...");
  
  display.clearDisplay();
  drawCenter("CALIBRATING", 10, 1);
  drawCenter("Keep beam CLEAR", 30, 1);
  display.display();
  
  delay(1000);
  
  // Take multiple readings
  long total = 0;
  int readings = 20;
  
  for (int i = 0; i < readings; i++) {
    int val = analogRead(PIN_SENSOR);
    total += val;
    Serial.printf("Reading %d: %d\n", i + 1, val);
    delay(50);
  }
  
  sensorBaseline = total / readings;
  
  Serial.printf("\n>>> BASELINE SET: %d <<<\n", sensorBaseline);
  Serial.printf("Trigger threshold: < %d (blocked)\n", sensorBaseline - 500);
  
  display.clearDisplay();
  drawCenter("CALIBRATION OK", 10, 1);
  drawCenter("Baseline:", 30, 1);
  drawCenter(String(sensorBaseline), 45, 2);
  display.display();
  
  delay(1500);
}

// --- VISUAL FX ---
void matrixIntro() {
  int columns[16];
  for (int i = 0; i < 16; i++)
    columns[i] = random(-20, 0);

  unsigned long start = millis();
  while (millis() - start < 2500) {
    display.clearDisplay();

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
    delay(50);
  }

  display.clearDisplay();
  drawCenter("BINARY", 15, 2);
  drawCenter("LOOP", 35, 2);
  drawCenter("v11.2", 55, 1);
  display.display();
  delay(1500);
}

// --- IDLE SCREEN ---
void showIdleScreen() {
  display.clearDisplay();
  
  // Title
  drawCenter("BINARY LOOP", 5, 1);
  display.drawLine(0, 15, 128, 15, SSD1306_WHITE);
  
  // Main message
  bool blink = (millis() / 500) % 2;
  if (blink) {
    drawCenter(">> CUT BEAM <<", 25, 1);
  } else {
    drawCenter("AWAITING INPUT", 25, 1);
  }
  
  // Sensor debug info
  display.drawRect(0, 40, 128, 24, SSD1306_WHITE);
  
  // Raw value
  display.setCursor(5, 44);
  display.print("RAW: ");
  display.print(sensorRawValue);
  display.print(" / ");
  display.print(sensorBaseline);
  
  // Status bar
  int barWidth = map(constrain(sensorRawValue, 0, 4095), 0, 4095, 0, 80);
  display.drawRect(5, 54, 82, 8, SSD1306_WHITE);
  display.fillRect(6, 55, barWidth, 6, SSD1306_WHITE);
  
  // Status text
  bool blocked = isSensorBlocked();
  display.setCursor(92, 54);
  display.print(blocked ? "BLOCK" : "CLEAR");
  
  display.display();
}

// --- TOKEN GENERATION ---
const int SHARED_SALT = 7919;

String generateToken(int points, int lvl) {
  unsigned long hash = ((unsigned long)points * SHARED_SALT + (unsigned long)lvl * 123) % 10000;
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
  if (d.bits > 8) d.bits = 8;

  if (lvl <= 5) d.key = 3;
  else if (lvl <= 10) d.key = 5;
  else if (lvl <= 15) d.key = 7;
  else if (lvl <= 20) d.key = 9;
  else if (lvl <= 25) d.key = 11;
  else d.key = 13;

  return d;
}

// --- PLAY LEVEL ---
int playLoop(int lvl) {
  LevelData d = getLevelData(lvl);

  // Generate binary strings
  String binaryKey = "";
  for (int i = d.bits - 1; i >= 0; i--)
    binaryKey += ((d.key >> i) & 1) ? "1" : "0";
  
  int cipherVal = random(0, (1 << d.bits));
  String cipherStr = "";
  for (int i = d.bits - 1; i >= 0; i--)
    cipherStr += ((cipherVal >> i) & 1) ? "1" : "0";
  
  int plainVal = cipherVal ^ d.key;
  
  // Initialize input
  String current = "";
  for (int i = 0; i < d.bits; i++) current += "0";

  // Show level intro
  display.clearDisplay();
  drawCenter("LEVEL " + String(lvl), 10, 2);
  drawCenter("KEY: " + binaryKey, 35, 1);
  drawCenter("DECRYPT IT!", 50, 1);
  display.display();
  delay(2000);

  int cursor = 0;
  unsigned long lastMove = millis();
  lastSensorState = isSensorBlocked(); // Reset state

  while (true) {
    // Exit button
    if (isButtonPressed()) {
      delay(200);
      return 2;
    }

    // Auto-advance cursor
    if (millis() - lastMove > CURSOR_SPEED) {
      cursor = (cursor + 1) % d.bits;
      lastMove = millis();
    }

    // Detect beam break
    if (detectBeamBreak()) {
      current[cursor] = (current[cursor] == '0') ? '1' : '0';
      Serial.printf("FLIP! Pos:%d Input:%s\n", cursor, current.c_str());
    }

    // Check win
    int currentVal = 0;
    for (int i = 0; i < d.bits; i++)
      if (current[i] == '1')
        currentVal |= (1 << (d.bits - 1 - i));

    if (currentVal == plainVal) {
      // Win animation
      for (int i = 0; i < 3; i++) {
        display.invertDisplay(true);
        delay(100);
        display.invertDisplay(false);
        delay(100);
      }
      
      display.clearDisplay();
      drawCenter("ACCESS", 20, 2);
      drawCenter("GRANTED", 40, 2);
      display.display();
      delay(1000);
      return 1;
    }

    // Draw game screen
    display.clearDisplay();
    
    // Header
    drawText("L" + String(lvl), 0, 0, 1);
    drawText(String(score), 100, 0, 1);
    display.drawLine(0, 9, 128, 9, SSD1306_WHITE);

    // KEY and CIPHER
    int startX = 64 - (d.bits * 6);
    drawText("K:" + binaryKey, startX - 10, 14, 1);
    drawText("C:" + cipherStr, startX - 10, 24, 1);

    // Input bits
    for (int i = 0; i < d.bits; i++) {
      int px = startX + i * 12;
      display.setCursor(px, 40);
      display.setTextSize(1);
      display.print(current[i]);
      
      if (i == cursor) {
        display.drawRect(px - 2, 38, 9, 12, SSD1306_WHITE);
      }
    }
    
    // Sensor indicator
    bool blocked = isSensorBlocked();
    display.setCursor(0, 56);
    display.print(blocked ? "[##]" : "[  ]");
    display.print(" CUT=FLIP");
    
    display.display();
    delay(20);
  }
}

// --- TOKEN SCREEN ---
void showTokenScreen(String token) {
  unsigned long start = millis();
  
  while (!isButtonPressed() && (millis() - start < 60000)) {
    display.clearDisplay();
    
    drawCenter("GAME OVER", 0, 1);
    display.drawLine(0, 10, 128, 10, SSD1306_WHITE);
    
    drawText("SCORE: " + String(score), 10, 15, 1);
    drawText("LEVEL: " + String(min(currentLevel, MAX_LEVEL)), 10, 25, 1);
    
    // Token box
    display.drawRect(15, 36, 98, 20, SSD1306_WHITE);
    drawCenter(token, 41, 2);
    
    if ((millis() / 500) % 2) {
      drawCenter("SCAN QR TO SUBMIT", 58, 1);
    }
    
    display.display();
    delay(100);
  }
  
  display.clearDisplay();
  drawCenter("RESETTING...", 30, 1);
  display.display();
  delay(1000);
}

// --- SETUP ---
void setup() {
  Serial.begin(115200);
  delay(500);
  
  Serial.println("\n\n=============================");
  Serial.println("   BINARY LOOP v11.2");
  Serial.println("=============================\n");
  
  // Pins
  pinMode(PIN_SENSOR, INPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  
  Serial.println("Pin Configuration:");
  Serial.printf("  Sensor: GPIO%d\n", PIN_SENSOR);
  Serial.printf("  Button: GPIO%d\n", PIN_BUTTON);
  Serial.printf("  OLED SDA: GPIO%d\n", PIN_OLED_SDA);
  Serial.printf("  OLED SCL: GPIO%d\n", PIN_OLED_SCL);
  
  // I2C on custom pins
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Serial.println("\nI2C initialized on custom pins");
  
  // OLED
  Serial.println("Initializing OLED...");
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("ERROR: OLED FAILED!");
    Serial.println("Check wiring:");
    Serial.println("  GND -> GND");
    Serial.println("  VCC -> 3.3V");
    Serial.println("  SDA -> D2 (GPIO2)");
    Serial.println("  SCL -> D15 (GPIO15)");
    
    // Flash LED to indicate error
    pinMode(2, OUTPUT);
    while(1) {
      digitalWrite(2, HIGH);
      delay(200);
      digitalWrite(2, LOW);
      delay(200);
    }
  }
  
  Serial.println("OLED: OK!");
  display.setTextColor(SSD1306_WHITE);
  display.clearDisplay();
  
  // Show init message
  display.clearDisplay();
  drawCenter("INITIALIZING", 20, 1);
  drawCenter("Please wait...", 40, 1);
  display.display();
  delay(500);
  
  // Calibrate sensor
  calibrateSensor();
  
  // Intro animation
  matrixIntro();
  
  // Ready
  display.clearDisplay();
  drawCenter("SYSTEM READY", 20, 2);
  drawCenter("Cut beam to start", 45, 1);
  display.display();
  delay(1500);
  
  Serial.println("\n=== SYSTEM READY ===");
  Serial.println("Cut the laser beam to start!\n");
}

// --- MAIN LOOP ---
void loop() {
  // Update sensor reading
  isSensorBlocked();
  
  // Debug output every 500ms
  static unsigned long lastDebug = 0;
  if (millis() - lastDebug > 500) {
    Serial.printf("Sensor: %d (baseline: %d) | %s\n", 
      sensorRawValue, sensorBaseline,
      isSensorBlocked() ? "BLOCKED" : "CLEAR");
    lastDebug = millis();
  }
  
  // Check for beam break to start game
  if (detectBeamBreak()) {
    Serial.println("\n>>> GAME STARTING! <<<\n");
    delay(300);
    
    score = 0;
    currentLevel = 1;
    
    // Game loop
    while (currentLevel <= MAX_LEVEL) {
      int result = playLoop(currentLevel);
      
      if (result == 1) {
        score += currentLevel * 100;
        currentLevel++;
        Serial.printf("Level PASSED! Score: %d\n", score);
      } else if (result == 2) {
        Serial.println("Exited by button");
        break;
      }
    }
    
    // Show token
    String token = generateToken(score, min(currentLevel, MAX_LEVEL));
    Serial.printf("\nFINAL - Score: %d, Token: %s\n", score, token.c_str());
    showTokenScreen(token);
    
    // Reset sensor state
    lastSensorState = false;
  }
  
  // Show idle screen
  showIdleScreen();
  delay(50);
}
