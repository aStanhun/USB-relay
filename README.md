# USB Relay V3.0 – BLE 4-Channel Tester & Encrypted PLC Vault

A compact, pocket-sized **4-channel relay controller** and **AES-256 encrypted password vault** built around the **ESP32-C3 SuperMini**. Designed specifically for industrial automation engineers, commissioning technicians, and maintenance personnel to simulate 24V signals (PLC digital inputs, VFD control terminals) and securely store project-specific credentials on the go.

Controlled directly from any mobile phone or laptop browser via **Web Bluetooth (BLE)** — no native app installation required.

---

## ✨ Features

* **4-Channel Relay Control:** Instant, zero-latency switching via Web Bluetooth (`writeValueWithoutResponse`).
* **Toggle & Pulse Modes:** Individual mode selector for each channel — switch between standard latching mode and **500 ms momentary pulse** mode.
* **Two-Way State Synchronization:** Real-time feedback (`BLE Notify`) keeps the web UI in sync across reconnections or hardware resets.
* **Hardware Panic Button:** Physical push-button (`GPIO7`) immediately turns off all relays and updates the web interface.
* **RGB Status Indicator (`GPIO6`):** Integrated WS2812B LED indicates device status:
  * 🔵 **Blue:** Advertising / Ready to connect
  * 🟢 **Green:** Connected to client
  * 🔴 **Red:** Disconnected / Wrong PIN / Lockout warning
  * ⚪ **White flash:** Hardware panic button triggered
* **AES-256 Encrypted Project Vault:** Store project numbers, device notes (PLCs, VFDs, HMIs), and passwords directly inside the ESP32's non-volatile flash memory (`Preferences`).
  * Client-side **AES-GCM 256-bit encryption** (PBKDF2 key derivation) ensures only unreadable ciphertext is stored on the flash.
  * Hardware **brute-force protection** locks authentication for 5 minutes after 3 failed PIN attempts.
  * **CSV Export & Import:** Easily back up or restore your encrypted project list using standard `.csv` files.

---

## 🔌 Hardware & Pinout

The hardware is based on an **ESP32-C3 SuperMini** driving 4 miniature relays via **BC847** NPN transistors with **S1M** flyback diodes.

| Component | ESP32-C3 Pin | Notes |
| :--- | :---: | :--- |
| **Relay 1 (T1)** | `GPIO2` | Active HIGH via 1kΩ base resistor |
| **Relay 2 (T2)** | `GPIO3` | Active HIGH via 1kΩ base resistor |
| **Relay 3 (T3)** | `GPIO4` | Active HIGH via 1kΩ base resistor |
| **Relay 4 (T4)** | `GPIO5` | Active HIGH via 1kΩ base resistor |
| **Status RGB LED** | `GPIO6` | WS2812B addressable LED (5V powered) |
| **Panic Button** | `GPIO7` | Active HIGH with 10kΩ external pull-down (`R9`) |

> ⚠️ **Industrial 24V Safety Note:** When switching purely resistive or optocoupled inputs (such as PLC Digital Inputs or VFD control terminals), no extra protection is needed. However, if you test **24V DC inductive loads** (solenoid valves, contactor coils, external relays), always connect a flyback diode (e.g., **1N4007**) in reverse parallel across the load coil to protect the miniature relay contacts.

---

## 🚀 Getting Started

### 1. Flashing the Firmware (Arduino IDE)
1. Install the **ESP32 board package** in Arduino IDE.
2. Select **ESP32C3 Dev Module** under *Tools -> Board*.
3. Open the firmware sketch (`.ino`), and change the default `MASTER_PIN` to your own password:
   ```cpp
   const String MASTER_PIN = "1234"; // Change this before uploading!
   ```
4. Compile and upload the code to the ESP32-C3 SuperMini.

### 2. Hosting the Web Interface (GitHub Pages)
Web Bluetooth requires a secure **HTTPS** connection:
1. Upload `index.html` to a public GitHub repository.
2. Go to **Settings -> Pages**, select the `main` branch (`/root`), and click **Save**.
3. Open your generated `https://YOUR_USERNAME.github.io/YOUR_REPO/` URL.

### 3. Browser Compatibility
* **Android / Windows / macOS / Linux:** Google Chrome, Microsoft Edge, or Opera *(on Linux, ensure `#enable-web-bluetooth` is enabled in `chrome://flags`)*.
* **iOS (iPhone / iPad):** Apple Safari does not support Web Bluetooth. Use the free **[Bluefy – Web BLE Browser](https://apple.com)** app from the App Store.

---

## 📁 Repository Structure

* `/firmware/` – Arduino C++ source code for ESP32-C3
* `/hardware/` – EAGLE schematic & PCB design files
* `index.html` – Single-file Web Bluetooth frontend (hosted via GitHub Pages)

---

## 📄 License

This project is open-source and available under the **MIT License**. Feel free to build, modify, and adapt it for your own automation toolkit!
