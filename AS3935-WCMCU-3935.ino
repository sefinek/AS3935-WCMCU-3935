#include <Wire.h>
#include "SparkFun_AS3935.h"

// --- Pin configuration and sensor setup ---
constexpr int SDA_PIN = 4;     // SI
constexpr int SCL_PIN = 13;    // SCL
constexpr int AS3935_IRQ = 5;           // Interrupt pin from the sensor
constexpr int LED_PIN = 2;              // LED indicator for lightning events
constexpr uint8_t AS3935_ADDR = 0x03;   // I2C address of the AS3935 sensor

// --- Interrupt type constants ---
constexpr uint8_t NOISE_INT     = 0x01;
constexpr uint8_t DISTURBER_INT = 0x04;
constexpr uint8_t LIGHTNING_INT = 0x08;

// --- Global objects and variables ---
SparkFun_AS3935 lightning(AS3935_ADDR);
volatile bool lightning_irq = false;
uint32_t strike_count = 0;

// --- Interrupt Service Routine (ISR) ---
void IRAM_ATTR as3935_isr() {
  lightning_irq = true;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("=== AS3935 Lightning Sensor ===");

  // Initialize I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(400000);

  // Initialize AS3935 sensor
  if (!lightning.begin()) {
    Serial.println("AS3935 initialization failed! Check SDA/SCL/IRQ wiring.");
    while (true) delay(100);
  }

  // Configure AS3935 sensor settings
  // lightning.resetSettings();
  // lightning.clearStatistics(true);        // optional: clear 15-minute measurement statistics
  lightning.setIndoorOutdoor(INDOOR);     // indoor or outdoor mode
  lightning.setNoiseLevel(2);             // background noise level: 0–7 (higher = less sensitive)
  lightning.watchdogThreshold(5);         // watchdog threshold: min energy to analyze signal (0–10)
  lightning.spikeRejection(6);            // spike rejection: shape filter for lightning pulses (0–15)
  lightning.lightningThreshold(1);        // number of strikes in 15min before interrupt (1, 5, 9, 16)
  lightning.maskDisturber(false);         // true = ignore disturbers, false = report them
  lightning.tuneCap(64);                  // optional antenna tuning
  // lightning.calibrateOsc();            // optional oscillator calibration

  // Configure interrupt pin
  pinMode(AS3935_IRQ, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(AS3935_IRQ), as3935_isr, RISING);

  // Configure LED pin
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.println("AS3935 initialized and ready!");
}

void loop() {
  if (lightning_irq) {
    lightning_irq = false;

    uint8_t it = lightning.readInterruptReg();
    if (it == LIGHTNING_INT) {
      strike_count++;
      uint8_t distance = lightning.distanceToStorm();
      uint32_t energy = lightning.lightningEnergy();

      Serial.printf("⚡ Lightning detected! Distance: %u km, Energy: %lu, Count: %lu\n",
                    distance, energy, strike_count);

      // Flash LED on lightning detection
      digitalWrite(LED_PIN, HIGH);
      delay(800);
      digitalWrite(LED_PIN, LOW);
    } else if (it == NOISE_INT) {
      Serial.println("⚠ Noise detected!");
    } else if (it == DISTURBER_INT) {
      Serial.println("⚠ Disturber detected!");
    } else if (it != 0x00 && it != 0xFF) {
      Serial.printf("❓ Unknown interrupt: 0x%02X\n", it);
    }
  }
}
