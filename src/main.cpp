#include <Arduino.h>

// P0 — toolchain and bench check. Nothing but blink and serial output.
//
// LED_BUILTIN on the ESP32-S3-DevKitC-1 is not a plain GPIO you can drive
// HIGH/LOW — it's an addressable (WS2812-style) RGB LED. The Arduino-ESP32
// core's board definition for this exact board id already knows which pin
// that LED is wired to and makes digitalWrite(LED_BUILTIN, ...) drive it as
// a simple on/off light. That's why the pin itself is never named here: we
// don't need to know whether this board revision wires it to GPIO38 or
// GPIO48 (CLAUDE.md flags this as varying by revision) — the framework
// already resolved that when it compiled the board definition.

const unsigned long BLINK_INTERVAL_MS = 500;

unsigned long lastToggleAt = 0;
bool ledOn = false;

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  delay(1000); // let the serial monitor attach before the first print
  Serial.println("Alarmo P0: boot OK");
}

void loop() {
  unsigned long now = millis();
  if (now - lastToggleAt >= BLINK_INTERVAL_MS) {
    lastToggleAt = now;
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
    Serial.printf("alive, uptime=%lus\n", now / 1000);
  }
}
