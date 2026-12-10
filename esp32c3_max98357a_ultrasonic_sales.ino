/*
 * ESP32-C3 SuperMini + MAX98357A + ULTRASONIC SENSOR (HC-SR04)
 * Offline Malayalam Voice Announcer
 * 
 * Hardware Wiring:
 *   Ultrasonic Sensor (HC-SR04 / HC-SR04P):
 *     VCC   -> ESP32 5V (VBUS)
 *     GND   -> ESP32 GND
 *     TRIG  -> ESP32 GPIO 4
 *     ECHO  -> ESP32 GPIO 5 (Put 1k resistor in series for 5V HC-SR04)
 * 
 *   MAX98357A I2S Amplifier:
 *     VIN     -> ESP32 5V (VBUS)
 *     GND     -> ESP32 GND
 *     BCLK    -> ESP32 GPIO 6
 *     LRC     -> ESP32 GPIO 7
 *     DIN     -> ESP32 GPIO 10
 *     SD_MODE -> ESP32 3.3V (REQUIRED: Wakes up amplifier!)
 *     GAIN    -> ESP32 GND (for 12dB boost)
 *     + / -   -> Speaker (4 - 8 ohm)
 */

#include <Arduino.h>
#include <ESP_I2S.h>
#include "voice_pcm.h"

// ================= PIN DEFINITIONS =============
#define TRIG_PIN  4     // Trigger Pin for Ultrasonic
#define ECHO_PIN  5     // Echo Pin for Ultrasonic

#define I2S_BCLK  6     // Bit Clock to MAX98357A BCLK
#define I2S_LRC   7     // Left/Right Word Clock to MAX98357A LRC
#define I2S_DOUT  10    // Serial Data to MAX98357A DIN

// ================= CONFIGURATION ===============
const float TRIGGER_DISTANCE_CM = 50.0;  // Trigger under 50 cm (0.5 meter)
const unsigned long COOLDOWN_MS = 2000;  // 2s cooldown between announcements
const float VOLUME_LEVEL = 0.75f;        // 75% volume level

// ================= GLOBALS =====================
I2SClass i2s;
unsigned long lastTriggerTime = 0;

void playVoice() {
  Serial.println(">>> [VOICE] Playing Announcement: 'Sales on first floor...'");

  int16_t stereoBuffer[128 * 2];
  const size_t CHUNK_SIZE = 128;

  for (size_t i = 0; i < VOICE_SAMPLE_COUNT; i += CHUNK_SIZE) {
    size_t count = min(CHUNK_SIZE, (size_t)(VOICE_SAMPLE_COUNT - i));

    for (size_t j = 0; j < count; j++) {
      int16_t raw = pgm_read_word(&voice_pcm[i + j]);
      int16_t sample = (int16_t)(raw * VOLUME_LEVEL);
      stereoBuffer[j * 2]     = sample; // Left
      stereoBuffer[j * 2 + 1] = sample; // Right
    }

    i2s.write((uint8_t*)stereoBuffer, count * sizeof(int16_t) * 2);
  }

  Serial.println(">>> [VOICE] Announcement complete.");
}

// Function to measure distance in centimeters
float getUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // 25000 µs timeout corresponds to ~4.3 meters max range
  long duration = pulseIn(ECHO_PIN, HIGH, 25000);

  if (duration == 0) {
    return -1.0; // Out of range or no obstacle
  }

  // Speed of sound: 343 m/s = 0.0343 cm/µs
  float distance_cm = (duration * 0.0343) / 2.0;
  return distance_cm;
}

void setup() {
  Serial.begin(115200);
  delay(1200);

  Serial.println("\n==============================================");
  Serial.println(" ESP32-C3 + ULTRASONIC + MAX98357A ANNOUNCER  ");
  Serial.println(" Detection: Under 50 cm (HC-SR04 Ultrasonic)");
  Serial.println("==============================================\n");

  // 1. Configure Ultrasonic Sensor Pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  // 2. Initialize MAX98357A I2S at 16kHz Stereo 16-bit
  i2s.setPins(I2S_BCLK, I2S_LRC, I2S_DOUT);
  if (i2s.begin(I2S_MODE_STD, VOICE_SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    Serial.println("[OK] MAX98357A I2S initialized.");
  } else {
    Serial.println("[!] ERROR: I2S begin failed!");
  }

  // 3. Startup Audio Test
  Serial.println(">>> Playing Startup Voice Test...");
  playVoice();

  Serial.println("\nSystem Ready! Monitoring ultrasonic distance under 50 cm...\n");
}

void loop() {
  static unsigned long lastSensorPoll = 0;
  if (millis() - lastSensorPoll >= 100) { // Poll every 100ms
    lastSensorPoll = millis();

    float distance = getUltrasonicDistance();

    if (distance > 0) {
      Serial.printf("Distance: %.1f cm\n", distance);

      // Trigger condition: Object detected under 200 cm (and above 4 cm)
      if (distance >= 4.0 && distance <= TRIGGER_DISTANCE_CM) {
        if (millis() - lastTriggerTime > COOLDOWN_MS) {
          Serial.printf(">>> Target detected within 50 cm (%.1f cm)! Triggering Voice...\n", distance);
          playVoice();
          lastTriggerTime = millis();
        }
      }
    } else {
      // Out of range (> 4 meters or open space)
      // Serial.println("Distance: Out of range (> 4m)");
    }
  }
}
