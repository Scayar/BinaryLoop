# PROJECT HANDOVER PROTOCOL: BINARY LOOP v10

**Date:** January 06, 2026
**Architect:** Scayar
**Client:** [Target Company/Entity]
**Status:** RELEASE_CANDIDATE (Stable)

---

## 1. Executive Summary
**Binary Loop** is a turnkey educational hardware platform designed to teach binary logic and cryptography. It consists of a physical game console (ESP32) and a verifying web terminal (Node.js). The system is fully offline, using a token-based air-gap protocol for secure verification.

## 2. Deliverables Checklist

### A. Source Code (`/src`)
*   `Unified_ESP32/`: Complete Firmware source code (PlatformIO/Arduino C++).
    *   **Core Logic**: `src/main.cpp` (Game Engine, Graphics, Token Gen).
    *   **Config**: `platformio.ini` (Library dependencies, Partition table).

### B. Web Platform (`/WebApp`)
*   `server.js`: Node.js Backend for Token Verification and Leaderboard management.
*   `public/`: Frontend assets (HTML5, CSS3 Cyberpunk UI, Vanilla JS).

### C. Documentation (`/root`)
*   `README.md`: Master Technical Manual (Hardware Setup & Wiring).
*   `answer_key.md`: Teacher's Guide with solutions for all 30 levels.
*   `LICENSE`: MIT Legal License.
*   `CONTRIBUTING.md`: Developer Standards.

## 3. Technical Specifications

*   **Encryption**: Symmetric Hashing (Salt `7919`).
*   **Hardware Compatibility**: ESP32 Dev Kit V1 (Tensilica Xtensa LX6).
*   **Display Protocol**: I2C (Address `0x3C`).
*   **Input Latency**: <5ms (Interrupt-based Rising Edge Detection).

## 4. Deployment Instructions

1.  **Hardware**: Flash `Unified_ESP32` to the board using PlatformIO.
2.  **Software**: Run `node server.js` on the host laptop.
3.  **Operation**: Connect WebApp via `localhost:3000`. No Internet required.

## 5. Maintenance / Scaling
*   **Adding Levels**: Modify `getLevelData()` in `main.cpp`. (Current Max: 30).
*   **Changing Security**: Update `SHARED_SALT` in both `main.cpp` and `server.js` simultaneously.

---
**Signed Off By:**
*Scayar (Lead Architect)*
