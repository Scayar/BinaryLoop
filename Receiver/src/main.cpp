#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_SSD1306.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <Wire.h>

/*
  Receiver ESP32 (Board 2) - Laser Beam Interceptor
  
  Hardware:
  - OLED Display (SSD1306, 0.96", I2C Addr 0x3C): SDA -> GPIO33, SCL -> GPIO32
  - Digital RGB LED (NeoPixel): Data -> GPIO27
  - IR Transmitter: Signal -> GPIO13
  - Signal Input from Sender: GPIO14
  
  Game Logic:
  - Level 1: Pattern Recognition - Block beam 3 times quickly to progress
  - Level 2: Binary Logic - Block specific bits of 4-bit pattern
  - Level 3: High-Speed Precision - Detect sync signal and intercept payload
  
  Libraries required:
  - Adafruit SSD1306
  - Adafruit GFX Library
  - Adafruit NeoPixel
  - IRremoteESP8266
*/

// --- Pin Definitions ---
const int PIN_OLED_SDA = 33;
const int PIN_OLED_SCL = 32;
const int PIN_RGB_DAT = 27;
const int PIN_IR_TX = 13;
const int PIN_INPUT = 14;

// --- Constants & Config ---
const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;
const int OLED_RESET = -1;
const int SCREEN_ADDRESS = 0x3C;
const int NUM_PIXELS = 1;

// --- Game Level Enum ---
enum GameLevel {
  LEVEL_1 = 1,
  LEVEL_2 = 2,
  LEVEL_3 = 3,
  LEVEL_COMPLETE = 4
};

// --- Global Objects ---
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_NeoPixel strip(NUM_PIXELS, PIN_RGB_DAT, NEO_GRB + NEO_KHZ800);
IRsend irsend(PIN_IR_TX);

// --- State Variables ---
bool currentLaserState = false;
bool lastLaserState = false;
GameLevel currentLevel = LEVEL_1;
bool firstRun = true;

// --- Level 1: Pattern Recognition ---
unsigned long lastBlockTime = 0;
int blockCount = 0;
const int BLOCKS_REQUIRED = 3;
const unsigned long BLOCK_TIMEOUT = 5000; // 5 seconds to complete pattern

// --- Level 2: Binary Logic ---
uint8_t targetPattern = 0b1011; // Target: 1011 (must block bits 0 and 2)
uint8_t currentPattern = 0b1111; // Start: 1111
int bitPosition = 0;
bool level2Active = false;
unsigned long bitTransmitTime = 0;
const unsigned long BIT_DURATION = 800; // 800ms per bit

// --- Level 3: High-Speed Precision ---
bool syncSignalDetected = false;
unsigned long payloadStartTime = 0;
const unsigned long SYNC_DURATION = 500; // 500ms sync signal
const unsigned long PAYLOAD_WINDOW = 100; // 100ms to intercept payload

// --- Forward Declarations ---
void handleStateChange(bool newState);
void updateDisplay();
void updateRgbLed();
void sendIrCommand(bool laserState);
void handleLevel1();
void handleLevel2();
void handleLevel3();
void advanceLevel();
void generateVictoryToken();
// NeoPixel test
void runNeoPixelPinTests();

// Enable automatic NeoPixel pin testing on startup (set to 0 to disable)
#define NEOPIXEL_TEST_MODE 0

// --- Setup ---
void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);
  Serial.println("--- Receiver ESP32 Initializing ---");

#if NEOPIXEL_TEST_MODE
  // Run NeoPixel pin tests and then stop further initialization so results are visible
  runNeoPixelPinTests();
  Serial.println("NeoPixel tests complete. Halting further setup for inspection.");
  for (;;) { delay(1000); }
#endif

  // Initialize Pins
  pinMode(PIN_INPUT, INPUT);

  // Initialize I2C
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Beam Interceptor");
  display.setCursor(0, 10);
  display.println("Initializing...");
  display.display();
  delay(2000);

  // Initialize NeoPixel
  strip.begin();
  strip.show();
  strip.setPixelColor(0, strip.Color(0, 0, 255)); // Blue startup
  strip.show();

  // Initialize IR
  irsend.begin();

  Serial.println("System Ready. Entering Game...");

  // Read initial state
  lastLaserState = digitalRead(PIN_INPUT);
  currentLaserState = lastLaserState;
  
  updateDisplay();
  updateRgbLed();
}

// --- Main Loop ---
void loop() {
  bool reading = digitalRead(PIN_INPUT);

  // Detect state change
  if (reading != lastLaserState) {
    handleStateChange(reading);
    lastLaserState = reading;
  }

  // Level-specific logic (runs continuously)
  switch (currentLevel) {
    case LEVEL_1:
      handleLevel1();
      break;
    case LEVEL_2:
      handleLevel2();
      break;
    case LEVEL_3:
      handleLevel3();
      break;
    case LEVEL_COMPLETE:
      // Victory! Display token
      break;
  }

  delay(10); // Prevent CPU hogging
}

// --- State Change Handler ---
void handleStateChange(bool newState) {
  Serial.print("Beam State Changed to: ");
  Serial.println(newState ? "ON" : "OFF");

  currentLaserState = newState;
  sendIrCommand(newState);

  // Laser blocked (newState = LOW/OFF)
  if (!newState) {
    switch (currentLevel) {
      case LEVEL_1:
        blockCount++;
        lastBlockTime = millis();
        Serial.println("Block detected! Count: " + String(blockCount));
        break;
      case LEVEL_2:
        // Record bit block for Level 2
        Serial.println("Bit block detected at position: " + String(bitPosition));
        break;
      case LEVEL_3:
        // Check if within payload window for Level 3
        if (syncSignalDetected && (millis() - payloadStartTime) < PAYLOAD_WINDOW) {
          Serial.println("PAYLOAD INTERCEPTED!");
          advanceLevel();
        }
        break;
    }
  }

  updateDisplay();
  updateRgbLed();
}

// --- Level 1: Pattern Recognition ---
void handleLevel1() {
  // Check if blocks timeout
  if (blockCount > 0 && (millis() - lastBlockTime) > BLOCK_TIMEOUT) {
    Serial.println("Block pattern timeout. Resetting...");
    blockCount = 0;
  }

  // Check if pattern complete
  if (blockCount >= BLOCKS_REQUIRED) {
    Serial.println("LEVEL 1 COMPLETE! Pattern Recognized!");
    blockCount = 0;
    delay(1000);
    advanceLevel();
  }
}

// --- Level 2: Binary Logic ---
void handleLevel2() {
  // Simulate transmitting 4-bit pattern at 800ms intervals
  // Sender should pulse for each bit position
  
  if (!level2Active) {
    level2Active = true;
    bitPosition = 0;
    bitTransmitTime = millis();
    Serial.println("Level 2: Starting 4-bit transmission...");
    Serial.println("Target pattern: 1011 (block bits 0 and 2)");
  }

  // Check if student blocks correct bits to transform 1111 -> 1011
  // Bit 0 (LSB): block to make 0
  // Bit 1: leave as 1
  // Bit 2: block to make 0
  // Bit 3: leave as 1

  // For this implementation: student has 5 seconds to block bits 0 and 2
  if ((millis() - bitTransmitTime) > 5000) {
    if ((currentPattern & 0x0B) == 0x0B) { // Check if pattern matches target
      Serial.println("LEVEL 2 COMPLETE! Binary pattern decoded!");
      level2Active = false;
      delay(1000);
      advanceLevel();
    } else {
      Serial.println("Level 2: Incorrect pattern. Try again...");
      currentPattern = 0b1111;
      level2Active = false;
      bitTransmitTime = millis();
    }
  }
}

// --- Level 3: High-Speed Precision ---
void handleLevel3() {
  // Check if sync signal (beam ON for 500ms) then wait for payload
  if (currentLaserState && !syncSignalDetected) {
    // Beam just turned ON - this could be sync signal
    syncSignalDetected = true;
    payloadStartTime = millis() + SYNC_DURATION;
    Serial.println("Level 3: Sync signal detected. Waiting for payload...");
  }

  // Reset if beam goes OFF too quickly (not a sync signal)
  if (!currentLaserState && syncSignalDetected) {
    unsigned long syncLength = millis() - (payloadStartTime - SYNC_DURATION);
    if (syncLength < (SYNC_DURATION - 100)) {
      syncSignalDetected = false;
      Serial.println("Level 3: False sync, resetting...");
    }
  }

  // Check if we're in payload window
  if (syncSignalDetected && millis() > payloadStartTime) {
    // Payload window is open - waiting for block
    if (!currentLaserState) {
      Serial.println("LEVEL 3 COMPLETE! Payload intercepted!");
      syncSignalDetected = false;
      delay(1000);
      advanceLevel();
    }

    // Timeout if payload window expires
    if ((millis() - payloadStartTime) > PAYLOAD_WINDOW) {
      syncSignalDetected = false;
      Serial.println("Level 3: Payload window closed. Try again...");
    }
  }
}

// --- Advance to Next Level ---
void advanceLevel() {
  if (currentLevel < LEVEL_COMPLETE) {
    currentLevel = (GameLevel)(currentLevel + 1);
    Serial.println("Advanced to Level " + String(currentLevel));
    
    if (currentLevel == LEVEL_COMPLETE) {
      Serial.println("ALL LEVELS COMPLETE! VICTORY!");
      generateVictoryToken();
    }
    
    updateDisplay();
    updateRgbLed();
  }
}

// --- Generate Victory Token ---
void generateVictoryToken() {
  // Generate a random 4-character token (numbers and letters)
  String token = "";
  const char chars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  for (int i = 0; i < 4; i++) {
    token += chars[random(36)];
  }
  Serial.println("Victory Token: " + token);
}

// --- Update Display ---
void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Title
  display.setCursor(0, 0);
  display.println("Beam Interceptor");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  // Level Info
  display.setCursor(0, 15);
  if (currentLevel == LEVEL_COMPLETE) {
    display.println("STATUS: COMPLETE!");
    display.setCursor(0, 25);
    display.println("Scan QR code");
  } else {
    display.println("Level: " + String(currentLevel) + "/3");
    display.setCursor(0, 25);
    
    switch (currentLevel) {
      case LEVEL_1:
        display.println("Block 3 times");
        display.setCursor(0, 35);
        display.println("Progress: " + String(blockCount) + "/" + String(BLOCKS_REQUIRED));
        break;
      case LEVEL_2:
        display.println("Pattern: 1111->1011");
        display.setCursor(0, 35);
        display.println("Block bits 0,2");
        break;
      case LEVEL_3:
        display.println("Intercept payload");
        display.setCursor(0, 35);
        display.println("After sync signal");
        break;
    }
  }

  // Laser status
  display.setCursor(0, 50);
  display.print("Beam: ");
  display.println(currentLaserState ? "ON" : "OFF");

  display.display();
}

// --- Update RGB LED ---
void updateRgbLed() {
  switch (currentLevel) {
    case LEVEL_1:
      strip.setPixelColor(0, strip.Color(0, 0, 255)); // Blue
      break;
    case LEVEL_2:
      strip.setPixelColor(0, strip.Color(128, 0, 128)); // Purple
      break;
    case LEVEL_3:
      strip.setPixelColor(0, strip.Color(255, 165, 0)); // Orange
      break;
    case LEVEL_COMPLETE:
      strip.setPixelColor(0, strip.Color(0, 255, 0)); // Green - Victory
      break;
  }
  strip.show();
}

// --- Send IR Command ---
void sendIrCommand(bool laserState) {
  // Standard NEC IR protocol
  // Address: 0x01, Command: 0xFF (ON) or 0x00 (OFF)
  // NEC format: Addr | ~Addr | Cmd | ~Cmd (32-bit)
  
  uint32_t irData;
  if (laserState) {
    irData = 0x01FEFF00; // ON command
    Serial.println("IR: ON");
  } else {
    irData = 0x01FE00FF; // OFF command
    Serial.println("IR: OFF");
  }
  
  irsend.sendNEC(irData, 32);
}

// --- NeoPixel Pin Test Routine ---
void runNeoPixelPinTests() {
  Serial.println("Starting NeoPixel pin tests...");

  // Candidate pins to test (includes D35)
  const int testPins[] = {27, 35, 2, 4, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26, 32, 33, 34};
  const int numPins = sizeof(testPins) / sizeof(testPins[0]);

  for (int i = 0; i < numPins; i++) {
    int p = testPins[i];
    Serial.println("\n--- Testing pin: " + String(p) + " ---");

    // Create a temporary NeoPixel instance for this pin
    Adafruit_NeoPixel tstrip(NUM_PIXELS, p, NEO_GRB + NEO_KHZ800);
    tstrip.begin();

    // Try red, green, blue at low brightness
    tstrip.setPixelColor(0, tstrip.Color(50, 0, 0));
    tstrip.show();
    Serial.println("Set RED");
    delay(500);

    tstrip.setPixelColor(0, tstrip.Color(0, 50, 0));
    tstrip.show();
    Serial.println("Set GREEN");
    delay(500);

    tstrip.setPixelColor(0, tstrip.Color(0, 0, 50));
    tstrip.show();
    Serial.println("Set BLUE");
    delay(500);

    tstrip.clear();
    tstrip.show();
    Serial.println("Cleared");

    // Small pause between pins
    delay(300);
  }

  Serial.println("\nNeoPixel pin tests finished.");
}

