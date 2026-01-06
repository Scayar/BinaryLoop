# BINARY LOOP: The Ultimate Laser Challenge (v10)

![Status](https://img.shields.io/badge/STATUS-OPERATIONAL-brightgreen) ![Version](https://img.shields.io/badge/VERSION-10.0-blue) ![Hardware](https://img.shields.io/badge/HARDWARE-ESP32-orange)

**Project Architect:** Scayar  
**Type:** Educational Hardware Puzzle & Verification System

---

## 1. Project Overview

**Binary Loop** is a hybrid physical-digital puzzle game designed to teach binary logic and cryptography concepts through an immersive "Cyberpunk" experience.

Players interact with a **Laser Tripwire** to "flip bits" on an OLED screen, attempting to decrypt a binary cipher using **XOR (Exclusive OR)** logic. The system operates in an **Offline Air-Gapped Mode**, generating a secure 4-digit verification token upon victory, which is then validated on a separate Web Dashboard.

### Core Objectives
*   **Gamification**: Turn Boolean Algebra into a high-stakes laser game.
*   **Security**: Demonstrate cryptographic hashing and "Zero-Trust" verification.
*   **Hardware Control**: Showcase real-time sensor processing on the ESP32.

---

## 2. System Architecture

The project consists of two independent but mathematically linked components:

### A. The Hardware (Game Console)
*   **Device**: ESP32 Dev Module (C++ Firmware)
*   **Role**: Hosts the game, processes laser input, and generates the encrypted token.
*   **Features**:
    *   **Matrix Intro**: Cinematic startup animation.
    *   **Anti-Cheat Input**: "Rising Edge" detection algorithm to prevent accidental triggers.
    *   **Token Generator**: Hashing algorithm `(Score * Salt + Level) % 10000`.

### B. The Software (Web Dashboard)
*   **Stack**: Node.js, Express, HTML5/CSS3 (Cyberpunk UI).
*   **Role**: Running on a teacher's laptop. Verifies tokens and displays the Leaderboard.
*   **Logic**: Contains the same "Shared Secret Salt" (7919) to reverse-engineer the token and validate the student's score.

---

## 3. How It Works (The Workflow)

1.  **The Challenge**: The student stands before the laser.
2.  **The Loop**: The OLED displays a **KEY** (e.g., `0011`) and a **CIPHER** (e.g., `1010`).
3.  **The solution**: The student must input the **PLAIN TEXT** by breaking the laser beam to flip bits.
    *   Logic: `PLAIN = CIPHER XOR KEY`.
    *   Example: `1010 XOR 0011 = 1001`.
4.  **The Token**: Upon completing 30 levels (or giving up), the ESP32 generates a unique code (e.g., `8492`).
5.  **Verification**: The student takes this code to the Laptop. The Web App checks if `8492` is a valid hash for the claimed score.
6.  **Leaderboard**: Valid scores are uploaded to the live rankings.

---

## 4. Hardware Setup & Pinout

| component | ESP32 Pin | Logic / Notes |
| :--- | :--- | :--- |
| **Laser Sensor (LDR)** | GPIO 26 | `INPUT_PULLUP` (HIGH = Blocked) |
| **NeoPixel (RGB)** | GPIO 27 | `DIN` (Data In) |
| **OLED (SDA)** | GPIO 32 | I2C Data |
| **OLED (SCL)** | GPIO 33 | I2C Clock |
| **Button (Reset)** | GPIO 12 | `INPUT_PULLUP` (Gnd to trigger) |

**Wiring Notes:**
*   Laser Module: Connect directly to 5V/GND (Always On).
*   Sensor Module: Digital Output to GPIO 26.

---

## 5. Software Installation

### Firmware (ESP32)
1.  Install **VS Code** + **PlatformIO Extension**.
2.  Open the `Unified_ESP32` folder.
3.  Connect ESP32 via USB.
4.  Click **Upload** (Arrow Icon).

### Web Dashboard (Laptop)
1.  Install **Node.js**.
2.  Open terminal in `WebApp` folder.
3.  Install dependencies:
    ```bash
    npm install express body-parser cors
    ```
4.  Start the server:
    ```bash
    node server.js
    ```
5.  Open Browser: `http://localhost:3000`

---

## 6. Token Algorithm (Technical)

The security relies on a symmetric hashing function with a shared secret.

**Mathematical Formula:**
```cpp
const int SALT = 7919; // Prime Number
Token = (Score * SALT + Level * 123) % 10000;
```

**Verification:**
The server performs a "Brute Force Reverse Lookup", scanning all possible valid scores (0 to 150,000) to check if any match the provided User Token. This makes it mathematically impossible to guess a valid token without knowing the algorithm and salt.

---

## 7. Troubleshooting

*   **Invalid Token?**: Ensure the student hasn't restarted the game. Each run generates a unique token.
*   **Sensor Stuck?**: Check "Diagnostics" on the ESP32 Start Screen. `[#]` means Blocked, `[ ]` means Clear.
*   **OLED Dark?**: Check I2C wiring (Pins 32/33).

---

*(c) 2026 Scayar. Built for Advanced Tech Education.*