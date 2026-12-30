#include <PicoWConnect.h>
#include "DeviceSecrets.h"

PicoWConnect network;
bool ready = false;
String apName;

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  apName = "PicoW-" + String(rp2040.getChipID()).substring(10);
  ready = network.begin(apName.c_str(), AP_PASSWORD, ADMIN_KEY, PicoWConnect::Mode::Auto, true);
}

void loop() {
  static uint32_t previous = 0;
  static bool hadSerial = false;
  if (ready) network.poll();
  const bool ap = network.isAP();
  digitalWrite(LED_BUILTIN, ready && (!ap || (millis() / 500) % 2));
  if (Serial && (!hadSerial || millis() - previous >= 5000)) {
    previous = millis();
    if (ready) {
      Serial.printf("PicoWConnect 0.1.0 | %s | http://%s/\n",
                    ap ? apName.c_str() : "STA", network.ip().toString().c_str());
    } else {
      Serial.println("Error al iniciar PicoWConnect. Comprueba LittleFS y el Wi-Fi.");
    }
  }
  hadSerial = bool(Serial);
  delay(1);
}
