#include <Arduino.h>

/*
  Sender ESP32 (Board 1) - Laser Control

  Hardware:
  - Laser diode module connected to: GPIO12
  - Signal wire to Receiver: GPIO14

  Game Modes:
  - Level 1: Simple ON/OFF toggle (3s ON, 2s OFF) for pattern recognition
  - Level 2: Slow 4-bit transmission (800ms per bit) for binary logic
  - Level 3: Fast sync + payload signal for high-speed precision

  Note: NON-BLOCKING using millis()
*/

// --- Pin Definitions ---
const int PIN_LASER = 12;   // Laser diode control pin
const int PIN_SIGNAL = 14;  // Signal line to Receiver

// --- Game Level Enum ---
enum GameMode {
  MODE_LEVEL1 = 1,
  MODE_LEVEL2 = 2,
  MODE_LEVEL3 = 3
};

// --- Timing Variables ---
unsigned long previousMillis = 0;
bool laserState = false;
GameMode currentMode = MODE_LEVEL1;

// --- Level 1: Pattern Recognition ---
const long DURATION_ON = 3000;  // 3 seconds ON
const long DURATION_OFF = 2000; // 2 seconds OFF

// --- Level 2: Binary Logic (4-bit transmission) ---
const uint8_t PATTERN_BINARY = 0b1111; // Start with 1111
const long BIT_DURATION = 800; // 800ms per bit
int level2_bitIndex = 0;
unsigned long level2_bitTimer = 0;

// --- Level 3: High-Speed Precision ---
const long SYNC_DURATION = 500; // 500ms sync signal
const long PAYLOAD_DELAY = 100; // 100ms after sync ends
const long PAYLOAD_DURATION = 50; // 50ms payload pulse
int level3_phase = 0; // 0=waiting, 1=sync, 2=payload
unsigned long level3_timer = 0;

// --- Forward Declarations ---
void handleLevel1();
void handleLevel2();
void handleLevel3();

void setup() {
  // Initialize Serial for debugging
  Serial.begin(115200);
  while (!Serial) { delay(10); }
  Serial.println("--- Sender ESP32 Initialized ---");

  // Initialize Pins
  pinMode(PIN_LASER, OUTPUT);
  pinMode(PIN_SIGNAL, OUTPUT);

  // Set initial state (start OFF)
  digitalWrite(PIN_LASER, LOW);
  digitalWrite(PIN_SIGNAL, LOW);
  laserState = false;
  previousMillis = millis();
  
  Serial.println("Starting Level 1 (Pattern Recognition)...");
  Serial.println("Listen for commands from Receiver on Serial Monitor");
}

void loop() {
  // Read serial input to switch levels
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command >= '1' && command <= '3') {
      currentMode = (GameMode)(command - '0');
      Serial.println("Switched to Mode: " + String(currentMode));
      laserState = false;
      digitalWrite(PIN_LASER, LOW);
      digitalWrite(PIN_SIGNAL, LOW);
      previousMillis = millis();
      level3_phase = 0;
      level2_bitIndex = 0;
    }
  }

  // Execute current game mode
  switch (currentMode) {
    case MODE_LEVEL1:
      handleLevel1();
      break;
    case MODE_LEVEL2:
      handleLevel2();
      break;
    case MODE_LEVEL3:
      handleLevel3();
      break;
  }
}

// --- Level 1: Pattern Recognition ---
// Simple 3s ON / 2s OFF toggle
void handleLevel1() {
  unsigned long currentMillis = millis();

  if (laserState) {
    // Currently ON, check if it's time to turn OFF
    if (currentMillis - previousMillis >= DURATION_ON) {
      laserState = false;
      digitalWrite(PIN_LASER, LOW);
      digitalWrite(PIN_SIGNAL, LOW);
      previousMillis = currentMillis;
      Serial.println("Level 1: Laser OFF");
    }
  } else {
    // Currently OFF, check if it's time to turn ON
    if (currentMillis - previousMillis >= DURATION_OFF) {
      laserState = true;
      digitalWrite(PIN_LASER, HIGH);
      digitalWrite(PIN_SIGNAL, HIGH);
      previousMillis = currentMillis;
      Serial.println("Level 1: Laser ON");
    }
  }
}

// --- Level 2: Binary Logic ---
// Transmit 4-bit pattern: 1111 (student must change to 1011)
// Each bit gets 800ms of ON time
void handleLevel2() {
  unsigned long currentMillis = millis();

  // Initialize bit timer on first run
  if (level2_bitTimer == 0) {
    level2_bitTimer = currentMillis;
    level2_bitIndex = 0;
  }

  // Check if current bit duration has elapsed
  if (currentMillis - level2_bitTimer >= BIT_DURATION) {
    level2_bitIndex++;
    level2_bitTimer = currentMillis;

    if (level2_bitIndex >= 4) {
      // All 4 bits sent, repeat cycle
      level2_bitIndex = 0;
      Serial.println("Level 2: Bit cycle complete, restarting...");
    }
  }

  // Turn on laser during bit transmission
  // Each bit position represents one bit of the pattern
  uint8_t currentBit = (PATTERN_BINARY >> level2_bitIndex) & 0x01;
  
  if (currentBit) {
    digitalWrite(PIN_LASER, HIGH);
    digitalWrite(PIN_SIGNAL, HIGH);
  } else {
    digitalWrite(PIN_LASER, LOW);
    digitalWrite(PIN_SIGNAL, LOW);
  }

  // Log bit changes
  static int lastBit = -1;
  if (lastBit != level2_bitIndex) {
    Serial.println("Level 2: Bit " + String(level2_bitIndex) + " = " + String(currentBit));
    lastBit = level2_bitIndex;
  }
}

// --- Level 3: High-Speed Precision ---
// Transmit sync signal (500ms) then payload pulse (50ms after 100ms delay)
void handleLevel3() {
  unsigned long currentMillis = millis();

  // Initialize timer
  if (level3_timer == 0) {
    level3_timer = currentMillis;
    level3_phase = 1; // Start with SYNC
    Serial.println("Level 3: Sending SYNC signal...");
  }

  switch (level3_phase) {
    case 1: // SYNC signal (500ms ON)
      digitalWrite(PIN_LASER, HIGH);
      digitalWrite(PIN_SIGNAL, HIGH);
      
      if (currentMillis - level3_timer >= SYNC_DURATION) {
        level3_phase = 2; // Move to payload delay
        level3_timer = currentMillis;
        Serial.println("Level 3: SYNC complete, waiting for payload window...");
      }
      break;

    case 2: // Wait period before payload (100ms)
      digitalWrite(PIN_LASER, LOW);
      digitalWrite(PIN_SIGNAL, LOW);
      
      if (currentMillis - level3_timer >= PAYLOAD_DELAY) {
        level3_phase = 3; // Send payload
        level3_timer = currentMillis;
        Serial.println("Level 3: PAYLOAD WINDOW OPEN - Student has 100ms to intercept!");
      }
      break;

    case 3: // Payload pulse (50ms)
      digitalWrite(PIN_LASER, HIGH);
      digitalWrite(PIN_SIGNAL, HIGH);
      
      if (currentMillis - level3_timer >= PAYLOAD_DURATION) {
        // Cycle complete, restart
        level3_phase = 0;
        level3_timer = 0;
        digitalWrite(PIN_LASER, LOW);
        digitalWrite(PIN_SIGNAL, LOW);
        Serial.println("Level 3: Cycle complete, restarting...");
      }
      break;

    case 0: // Idle (wait 2 seconds before next cycle)
      digitalWrite(PIN_LASER, LOW);
      digitalWrite(PIN_SIGNAL, LOW);
      
      if (currentMillis - level3_timer >= 2000) {
        level3_timer = 0;
      }
      break;
  }
}
