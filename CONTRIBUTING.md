# Contributing to Binary Loop

Thank you for your interest in the **Binary Loop** project. This document outlines the standards for contributing to the codebase.

## Code Style
*   **C++ (Firmware)**: Follow Arduino style guidelines. Use `camelCase` for variables and functions. Comments are mandatory for logic blocks.
*   **JavaScript (Web)**: Use ES6+ syntax. `const` over `var`. Async/Await for API calls.

## Architecture
The system relies on a strict **Zero-Trust** separation:
1.  **Hardware (ESP32)**: Generates Tokens based on a cryptographic seed.
2.  **Software (Node.js)**: Verifies Tokens using the same seed.
*   *Crucial*: If you change the `SHARED_SALT` in the Firmware, you MUST update it in `server.js`.

## Pull Requests
1.  Fork the repository.
2.  Create a feature branch (`git checkout -b feature/AmazingFeature`).
3.  Commit your changes (`git commit -m 'Add some AmazingFeature'`).
4.  Push to the branch (`git push origin feature/AmazingFeature`).
5.  Open a Pull Request.

## Security
*   Never commit real passwords or API keys.
*   The `leaderboard.json` file is ignored in `.gitignore` to prevent data leaks.

---
*(c) 2026 Scayar*
