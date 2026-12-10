# ESP32-C3 I2S Digital Audio Proximity Announcer

[![Platform: ESP32-C3](https://img.shields.io/badge/Platform-ESP32--C3-E7352C?style=flat-square&logo=espressif&logoColor=white)](https://github.com/ALWINTR/ESP32-VL53L0X-Audio-Announcer)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

Offline **ESP32-C3 I2S voice announcement node** pairing distance sensing (`< 50 cm` trigger threshold with `2 s` cooldown) with a **MAX98357A Class-D I2S DAC amplifier** streaming embedded PROGMEM 16-bit PCM speech directly without Wi-Fi or SD storage.

## Hardware Pinout

| Peripheral | ESP32-C3 GPIO | Signal |
| :--- | :--- | :--- |
| MAX98357A Amplifier | `GPIO 6` / `7` / `10` | `BCLK` / `LRC` / `DIN` (`SD_MODE -> 3.3V`) |
| Ultrasonic Ranging Sensor | `GPIO 4` / `5` | `TRIG` / `ECHO` (via series resistor) |
