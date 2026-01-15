# BINARY LOOP: The Ultimate Laser Challenge (v11)

![Status](https://img.shields.io/badge/STATUS-OPERATIONAL-brightgreen) ![Version](https://img.shields.io/badge/VERSION-11.0-blue) ![Hardware](https://img.shields.io/badge/HARDWARE-ESP32-orange) ![Backend](https://img.shields.io/badge/BACKEND-PHP-purple)

**Project Architect:** Scayar  
**Type:** Wall-Mounted Physical Cyber-Challenge & Mobile Uplink

---

## 🎮 Project Overview

**Binary Loop** is a hybrid physical-digital puzzle game designed to teach binary logic and cryptography concepts through an immersive "Cyberpunk" experience.

Players interact with a **Laser Tripwire** to "flip bits" on an OLED screen, attempting to decrypt a binary cipher using **XOR (Exclusive OR)** logic. The system operates in an **Offline Air-Gapped Mode**, generating a secure 4-digit verification token upon victory, which is then validated on a separate PHP Web Dashboard.

### Core Objectives
* **Gamification**: Turn Boolean Algebra into a high-stakes laser game
* **Security**: Demonstrate cryptographic hashing and "Zero-Trust" verification
* **Hardware Control**: Showcase real-time sensor processing on the ESP32
* **Anti-Cheat**: Token-based verification prevents score manipulation

---

## 🔄 The Student Journey (A to Z Flow)

### Phase 1: The Interception (Attraction)
* **Status**: Device in Idle Mode - "Matrix Rain" animation with "SIGNAL ENCRYPTED... AWAITING DECRYPTION"
* **Action**: Student sees laser beam and glowing electronics
* **Trigger**: Student puts hand through laser beam
* **Feedback**: Game initializes immediately

### Phase 2: The Decryption (The Challenge)
* **The Puzzle**: Screen displays XOR logic puzzle
  ```
  CIPHER: 1 0 1 0
  KEY:    0 0 1 1
  TARGET: _ _ _ _ (Student must create 1 0 0 1)
  ```
* **Interaction**: Student waves hand through laser like a hacker breaking a sensor
* **Visual Feedback**: Each beam break flips a bit on OLED in real-time
* **Result**: 
  - ✓ Success: Screen flashes "ACCESS GRANTED", level increases
  - ✗ Failure: Screen flashes "DATA CORRUPTED"

### Phase 3: The Extraction (The Reward)
* **Completion**: After 30 levels (or exit), session ends
* **The Token**: ESP32 generates cryptographic 4-digit code (e.g., `9482`)
* **Display**: `DATA SECURED. TOKEN: [9482] - SCAN QR CODE ON WALL`

### Phase 4: The Uplink (Mobile Integration)
1. **Scan**: Student scans QR Code on poster
2. **Interface**: Mobile-optimized Web Dashboard opens
3. **Input**: Student enters Name, Class, and Token
4. **Verify**: Tap "UPLOAD DATA"

### Phase 5: The Validation & Glory (Leaderboard)
* **Processing**: PHP server verifies token using reverse-hash
* **Feedback**:
  - ✓ Valid: Green screen - "UPLOAD COMPLETE. SCORE VERIFIED"
  - ✗ Invalid: Red screen - "ERROR: INVALID HASH"
* **Leaderboard**: Student sees their rank in live global rankings

---

## 🔧 Hardware Setup & Pinout

### Required Components
| Component | Description |
|-----------|-------------|
| ESP32 Dev Module | Main controller |
| OLED 0.96" (SSD1306) | 128x64 I2C Display |
| Laser Module | 5V laser diode |
| Laser Receiver | IR/LDR sensor module |
| Push Button | Reset/Exit button |

### Wiring Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                      ESP32 PINOUT                           │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  OLED 0.96" (SSD1306)          LASER RECEIVER              │
│  ├── GND  → ESP32 GND          ├── GND → ESP32 GND         │
│  ├── VDD  → ESP32 3.3V         ├── VCC → ESP32 VIN (5V)    │
│  ├── SCK  → ESP32 D15          └── OUT → ESP32 D35         │
│  └── SDA  → ESP32 D2                                        │
│                                                             │
│  BUTTON                         LASER MODULE (Always On)   │
│  ├── Pin1 → ESP32 D12          ├── VCC → 5V Power Supply   │
│  └── Pin2 → ESP32 GND          └── GND → GND               │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

### Pin Summary Table
| Component | ESP32 Pin | Notes |
|-----------|-----------|-------|
| **OLED SDA** | GPIO 2 (D2) | I2C Data |
| **OLED SCK** | GPIO 15 (D15) | I2C Clock |
| **OLED VDD** | 3.3V | Power |
| **OLED GND** | GND | Ground |
| **Laser Receiver OUT** | GPIO 35 (D35) | Signal input |
| **Laser Receiver VCC** | VIN (5V) | Power |
| **Laser Receiver GND** | GND | Ground |
| **Button** | GPIO 12 (D12) | Internal pullup, press to GND |

---

## 💻 Software Installation

### Firmware (ESP32)

1. Install **VS Code** + **PlatformIO Extension**
2. Open the `Unified_ESP32` folder
3. Connect ESP32 via USB
4. Click **Upload** (Arrow Icon)

### Web Dashboard (PHP)

#### Option 1: XAMPP (Windows)
```bash
# 1. Install XAMPP from https://www.apachefriends.org/
# 2. Copy WebApp folder to C:\xampp\htdocs\binaryloop
# 3. Start Apache from XAMPP Control Panel
# 4. Open: http://localhost/binaryloop
```

#### Option 2: Built-in PHP Server
```bash
cd WebApp
php -S localhost:8000
# Open: http://localhost:8000
```

#### Option 3: Live Server (Any Web Host)
```bash
# Upload WebApp folder to your web hosting
# Ensure PHP 7.4+ is installed
# Access via your domain
```

---

## 🔐 Token Algorithm (Technical)

The security relies on a symmetric hashing function with a shared secret.

### Mathematical Formula
```
SALT = 7919 (Prime Number)
Token = (Score × SALT + Level × 123) % 10000
```

### Example
```
Score = 3000, Level = 10
Token = (3000 × 7919 + 10 × 123) % 10000
Token = (23757000 + 1230) % 10000
Token = 8230
```

### Verification Process
The PHP server performs a **Brute Force Reverse Lookup**, scanning all possible valid scores (0 to 150,000) to check if any match the provided token. This makes it **mathematically impossible** to guess a valid token without playing the game.

### Anti-Cheat Measures
1. **Token Uniqueness**: Each game session generates a unique token
2. **Duplicate Detection**: Same token can't be submitted twice
3. **Score Validation**: Invalid tokens result in 0 score
4. **Rising Edge Detection**: Sensor triggers only on beam break (not hold)

---

## 📁 Project Structure

```
BinaryLoop/
├── Unified_ESP32/
│   ├── src/
│   │   └── main.cpp          # ESP32 firmware
│   ├── platformio.ini        # PlatformIO config
│   └── data/                 # SPIFFS data (unused)
├── WebApp/
│   ├── api.php               # PHP API backend
│   ├── index.php             # Redirect to public
│   ├── leaderboard.json      # Score database
│   └── public/
│       ├── index.html        # Main UI
│       ├── script.js         # Frontend logic
│       └── style.css         # Cyberpunk styling
├── poster.png                # QR Code poster
└── readme.md                 # This file
```

---

## 🛠 Troubleshooting

| Issue | Solution |
|-------|----------|
| **OLED not working** | Check I2C wiring (SDA→D2, SCK→D15), verify address 0x3C |
| **Sensor not detecting** | Check VCC→VIN, OUT→D35. Test with Serial monitor |
| **Invalid token** | Ensure student didn't restart game. Each run = new token |
| **PHP errors** | Check PHP 7.4+ installed, verify file permissions |
| **Leaderboard empty** | Ensure `leaderboard.json` exists and is writable |

---

## 📋 Teacher Answer Sheet

Fixed keys for each level range (for verification):

| Levels | Key (Binary) | Key (Decimal) |
|--------|--------------|---------------|
| 1-5 | 0011 | 3 |
| 6-10 | 0101 | 5 |
| 11-15 | 0111 | 7 |
| 16-20 | 1001 | 9 |
| 21-25 | 1011 | 11 |
| 26-30 | 1101 | 13 |

**XOR Logic**: `PLAIN = CIPHER XOR KEY`

---

## 📜 License

MIT License - See [LICENSE](LICENSE) file

---

## 👨‍💻 Author

**Scayar**
- Website: [scayar.com](https://scayar.com)
- GitHub: [@Scayar](https://github.com/Scayar)

---

*(c) 2026 Scayar. Built for Advanced Tech Education.*
