# Laser Beam Interceptor - Setup & Fixes Guide

## What Was Fixed

### 1. ✅ **File Structure Cleaned**
- **Deleted:** `Sender.ino` and `Receiver.ino` (duplicates)
- **Reason:** PlatformIO uses `src/main.cpp` as the canonical source. Having `.ino` files causes conflicts.
- **Result:** Now only `Sender/src/main.cpp` and `Receiver/src/main.cpp` exist

### 2. ✅ **Cleaned Up Receiver IR Code**
- **Removed:** Messy comments and duplicate logic in `sendIrCommand()` function
- **Simplified:** Now uses clean NEC protocol format
```cpp
// Standard NEC: Addr | ~Addr | Cmd | ~Cmd (32-bit)
irsend.sendNEC(irData, 32);
```

### 3. ✅ **Implemented 3-Level Game State Machine**
The game now properly progresses through three educational levels:

#### **Level 1: Pattern Recognition** (Blue LED)
- **Goal:** Block the beam 3 times within 5 seconds
- **Learning:** Timing and rhythm recognition
- **Success:** All 3 blocks detected → Advance to Level 2

#### **Level 2: Binary Logic** (Purple LED)
- **Goal:** Transmit pattern `1111`, student must block bits 0 and 2 to change it to `1011`
- **Learning:** Binary number systems and bit manipulation
- **Transmission:** Each bit gets 800ms of laser time
- **Success:** Correct pattern achieved → Advance to Level 3

#### **Level 3: High-Speed Precision** (Orange LED)
- **Goal:** Detect 500ms sync signal, then intercept payload within 100ms window
- **Learning:** Microsecond timing and signal detection
- **Sequence:** Sync (500ms ON) → Wait (100ms OFF) → Payload (50ms ON)
- **Success:** Block during payload window → Victory!

### 4. ✅ **Updated Sender for Game Modes**
Sender now transmits different patterns per level:
- **Level 1:** Simple 3s ON / 2s OFF toggle
- **Level 2:** 4-bit serial transmission (800ms per bit)
- **Level 3:** Sync-payload pattern (500ms sync + 100ms delay + 50ms payload)

**To switch levels on Sender:** Type `1`, `2`, or `3` in Serial Monitor

### 5. ✅ **Updated Display (OLED)**
- Shows current level (1-3)
- Shows level-specific instructions
- Shows progress (Level 1 block count)
- Shows beam status (ON/OFF)
- Victory screen with QR code instruction

### 6. ✅ **Color-Coded LEDs**
- 🔵 Blue = Level 1
- 🟣 Purple = Level 2  
- 🟠 Orange = Level 3
- 🟢 Green = Victory!

---

## How to Upload & Test

### **Hardware Setup**
1. **Connect two ESP32 boards:**
   - Sender: GPIO12 (laser), GPIO14 (signal to receiver)
   - Receiver: GPIO14 (input), GPIO33/32 (OLED I2C), GPIO35 (RGB), GPIO13 (IR)

2. **Verify COM ports:**
   - Open Device Manager (Windows)
   - Find two COM ports for your ESP32s
   - Update `platformio.ini` in both folders if needed

### **Upload Steps**

#### **Option A: Using PlatformIO in VS Code**
1. Install "PlatformIO IDE" extension if not already installed
2. Open the Sender folder in VS Code
3. Click **PlatformIO: Build** (checkmark icon)
4. Click **PlatformIO: Upload** (arrow icon)
5. Repeat for Receiver folder

#### **Option B: Using Arduino IDE**
1. Open `Sender/src/main.cpp` in Arduino IDE
2. Verify board is set to `ESP32 Dev Module`
3. Set upload speed to `115200`
4. Select correct COM port
5. Click Upload
6. Repeat for Receiver

### **Testing Sequence**
1. **Open Serial Monitor** on Sender (COM port, 115200 baud)
2. **Type `1`** to start Level 1
3. **Verify Receiver OLED** shows "Level: 1/3"
4. **Block the laser beam 3 times** (quickly)
5. Should see: "LEVEL 1 COMPLETE!" message
6. **Type `2`** to advance to Level 2
7. **Block specific bits** as instructed
8. **Type `3`** for Level 3 (hardest challenge)
9. **Intercept the payload** after the sync signal
10. Success! Victory token generated and displayed

---

## Code Problems Fixed

| Problem | Issue | Fix |
|---------|-------|-----|
| **Duplicate files** | `.ino` and `src/main.cpp` conflicted | Deleted `.ino` files |
| **No game logic** | Code only toggled ON/OFF | Implemented 3-level state machine |
| **Messy IR function** | Multiple comment attempts, unclear logic | Cleaned to 3-line standard NEC format |
| **No level progression** | No way to advance through game | Added `advanceLevel()` function |
| **Poor display info** | Showed generic laser state only | Updated to show level, progress, instructions |
| **Single color LED** | Always showed one color | Color changes per level (blue→purple→orange→green) |
| **Incomplete receiver code** | File ended abruptly | Rewrote with complete game state machine |

---

## Timing Parameters (Tunable)

You can adjust these in the code if the game is too easy/hard:

**Level 1:**
- `BLOCKS_REQUIRED = 3` (number of blocks needed)
- `BLOCK_TIMEOUT = 5000` (ms to complete pattern)

**Level 2:**
- `BIT_DURATION = 800` (ms per bit transmission)

**Level 3:**
- `SYNC_DURATION = 500` (ms sync signal length)
- `PAYLOAD_DELAY = 100` (ms wait before payload)
- `PAYLOAD_WINDOW = 100` (ms to intercept payload)

---

## Serial Debug Output

**Sender Console Example:**
```
--- Sender ESP32 Initialized ---
Starting Level 1 (Pattern Recognition)...
Level 1: Laser ON
Level 1: Laser OFF
[Type "2" to advance]
Switched to Mode: 2
Level 2: Bit 0 = 1
Level 2: Bit 1 = 1
Level 2: Bit 2 = 1
Level 2: Bit 3 = 1
```

**Receiver Console Example:**
```
--- Receiver ESP32 Initializing ---
System Ready. Entering Game...
Block detected! Count: 1
Block detected! Count: 2
Block detected! Count: 3
LEVEL 1 COMPLETE! Pattern Recognized!
Advanced to Level 2
Level 2: Starting 4-bit transmission...
Target pattern: 1011 (block bits 0 and 2)
```

---

## Next Steps (Optional Enhancements)

1. **Wireless Communication:** Add WiFi/Bluetooth to sync Sender/Receiver automatically
2. **Leaderboard Integration:** Store victory tokens in cloud database
3. **Difficulty Modes:** Add "Easy" / "Hard" variants
4. **Sound Effects:** Add buzzer for feedback
5. **More Sensors:** Add temperature, motion detection for additional challenges
6. **Mobile App:** Scan QR codes and track scores

---

## Files Modified

- ✅ [Sender/src/main.cpp](Sender/src/main.cpp) - Complete rewrite with game modes
- ✅ [Receiver/src/main.cpp](Receiver/src/main.cpp) - Complete rewrite with state machine
- ✅ [Sender/platformio.ini](Sender/platformio.ini) - Added monitor_port
- ✅ [Receiver/platformio.ini](Receiver/platformio.ini) - Added monitor_port
- 🗑️ Deleted: `Sender.ino`
- 🗑️ Deleted: `Receiver.ino`

---

**Status: ✅ READY TO UPLOAD AND TEST**
