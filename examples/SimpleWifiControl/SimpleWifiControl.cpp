/**
 *  Control a motor from a web page with the three buttons of a Powered Up remote.
 *
 *  Enter your Wi-Fi network below, then open http://lpf2.local/ (or the printed IP
 *  address) in a browser in the same network. Everybody in it can use the page.
 *
 *  Lpf2::SimpleHub version of the example "wifi_control" of esp32_PoweredUp by
 *  Geert Roumen (https://github.com/lemio/esp32_PoweredUp).
 */

#include <Arduino.h>

#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "Lpf2/SimpleHub.hpp"

#define WIFI_SSID "your-network"
#define WIFI_PASSWORD "your-password"
#define HOST_NAME "lpf2"

Lpf2::SimpleHub hub;
WebServer server(80);

const char PAGE[] = R"html(<!DOCTYPE html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LPF2 remote</title>
<style>
  body { display: grid; justify-content: center; gap: 1.5rem; padding: 2rem; background: #222; }
  button { width: 9rem; height: 9rem; border: 0; border-radius: 50%; font: bold 3rem sans-serif;
           color: #fff; background: #888; touch-action: manipulation; }
  button:active { filter: brightness(0.7); }
  .stop { background: #c00; font-size: 2rem; }
</style>
<button data-power="100" aria-label="Forward">+</button>
<button data-power="0" class="stop">STOP</button>
<button data-power="-100" aria-label="Backward">&minus;</button>
<script>
  for (const button of document.querySelectorAll("button"))
    button.onpointerdown = () => fetch("/motor?power=" + button.dataset.power, { method: "POST" });
</script>
</html>
)html";

void setup()
{
    Serial.begin(981200);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED)
    {
        Serial.println("Connecting to Wi-Fi...");
        delay(1000);
    }
    MDNS.begin(HOST_NAME);
    Serial.printf("Open http://%s.local/ or http://%s/\n", HOST_NAME, WiFi.localIP().toString().c_str());

    server.on("/", HTTP_GET, []() { server.send(200, "text/html", PAGE); });
    server.on("/motor", HTTP_POST, []() {
        hub.setMotor(server.arg("power").toInt());
        server.send(204);
    });
    server.begin();
}

void loop()
{
    hub.update();
    server.handleClient();
    vTaskDelay(1);
}
