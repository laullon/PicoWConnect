#include <PicoWConnect.h>
#include <SimpleMDNS.h>
#include "Home.h"

PicoWConnect network;
bool ready = false;

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  String apName = "PicoW-" + String(rp2040.getChipID()).substring(10);
  network.setHomePage(appHome);
  ready = network.begin(apName.c_str(), PicoWConnect::Mode::Auto, true);
}

void loop() {
  static uint32_t previous = 0;
  static bool hadSerial = false;
  if (ready) network.poll();
  const bool ap = network.isAP();
  static bool announced = false;
  if (ready && !ap && !announced && WiFi.connected() && MDNS.begin(network.deviceName())) {
    MDNS.addService("http", "tcp", 80);
    announced = true;
  }
  if (ap && announced) {
    MDNS.end();
    announced = false;
  }
  digitalWrite(LED_BUILTIN, ready && (!ap || (millis() / 500) % 2));
  if (Serial && (!hadSerial || millis() - previous >= 5000)) {
    previous = millis();
    if (ready) {
      Serial.printf("PicoWConnect %s | %s | %s | http://%s/ | %s\n",
                    network.version(), network.deviceName(), ap ? "AP" : "STA",
                    network.ip().toString().c_str(),
                    network.connectionInfo());
    } else {
      Serial.println("Error al iniciar PicoWConnect. Comprueba LittleFS y el Wi-Fi.");
    }
  }
  hadSerial = bool(Serial);
  delay(1);
}
