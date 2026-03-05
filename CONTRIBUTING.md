# Contributing to Binary Loop

Thank you for your interest in **Binary Loop**! This document outlines the standards for contributing.

## Architecture

The system relies on a strict **Zero-Trust** separation between hardware and software:

1. **Hardware (ESP32)**: Generates tokens using a cryptographic salt (`SALT = 7919`)
2. **Software (PHP API)**: Verifies tokens using the same salt via brute-force reverse lookup

> **Critical**: If you change `SHARED_SALT` in the firmware (`main.cpp`), you **MUST** update it in `api.php` as well.

## Code Style

- **C++ (Firmware)**: Follow Arduino style guidelines. Use `camelCase` for variables and functions.
- **PHP (Backend)**: PSR-12 coding style. Use meaningful function names.
- **JavaScript (Frontend)**: ES6+ syntax. `const` over `var`. Async/Await for API calls.
- **CSS**: Use CSS custom properties (variables) defined in `:root`.

## Pull Requests

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request with a clear description

## Reporting Issues

- Use GitHub Issues for bug reports and feature requests
- Include steps to reproduce for bugs
- Specify hardware configuration if the issue is firmware-related

## Security

- Never commit passwords, API keys, or sensitive data
- The `leaderboard.json` file should not be committed (it's in `.gitignore`)
- Do not expose the `SHARED_SALT` value in client-side code

---

*&copy; 2026 Scayar*
