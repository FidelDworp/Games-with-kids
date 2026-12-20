/*
  Ultrasoon-Slinger Experiment - Leon's ESP32 Lab
  =================================================
  Basisversie (v0): continue afstandsmeting met de HC-SR04, live
  weergave op een ingebouwde webpagina (cijfers + curve).

  Nog GEEN periode-/dempingsanalyse - dat rekenwerk doet Leon zelf
  op basis van de grafiek / gedownloade data, in een latere stap.

  Bedrading: zie Ultrasoon_ESP32_bedrading.svg
    HC-SR04 VCC  -> ESP32 5V (VIN)
    HC-SR04 GND  -> ESP32 GND
    HC-SR04 TRIG -> ESP32 GPIO5   (rechtstreeks, 3.3V uit de ESP32 is prima)
    HC-SR04 ECHO -> spanningsdeler (R1=1k, R2=2k) -> ESP32 GPIO18
                    (ECHO geeft 5V terug, de deler brengt dit naar ~3.3V)

  Benodigde libraries (Sketch > Include Library > Manage Libraries):
    - ESPAsyncWebServer  (by ESP32Async / Me-No-Dev)
    - AsyncTCP           (by ESP32Async / Me-No-Dev)

  Board: "ESP32 Dev Module" (Tools > Board)

  Bestanden in deze sketch (twee tabbladen in de Arduino IDE):
    - Ultrasoon_Slinger_v0.ino   <- deze hoofdcode
    - index_html.h               <- de ingebouwde webpagina (HTML/CSS/JS)

  De webpagina staat bewust in een apart headerbestand: Arduino's
  automatische prototype-scanner begrijpt raw strings niet en struikelt
  anders over JavaScript-code (zoals "async function ...") binnen de
  HTML-tekst. Zet index_html.h gewoon in dezelfde sketch-map, of open
  hem als tweede tabblad in de IDE (Nieuw tabblad > naam "index_html.h").
*/

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include "index_html.h"

// ---- WIFI: hier je eigen thuiswifi-gegevens invullen ----
const char* WIFI_SSID     = "JOUW_WIFI_SSID";
const char* WIFI_PASSWORD = "JOUW_WIFI_WACHTWOORD";
const char* MDNS_NAAM     = "leonlab";   // pagina bereikbaar via http://leonlab.local

// ---- Sensor-pinnen (zie bedradingsschema) ----
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;

// ---- Hoe vaak een nieuwe meting nemen ----
const unsigned long METINGSINTERVAL_MS = 150;  // elke 150 ms
unsigned long laatsteMeting = 0;

float huidigeAfstandCm = 0;  // laatst geldige meting, wordt door /data getoond

AsyncWebServer server(80);

// -----------------------------------------------------------------
// Eén afstandsmeting met de HC-SR04, resultaat in cm.
// Geeft -1 terug als er geen geldig echo-signaal was (buiten bereik).
// -----------------------------------------------------------------
float meetAfstandCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // pulseIn wacht op de ECHO-puls; timeout na 30ms (~5m, ruim genoeg)
  unsigned long duurMicros = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (duurMicros == 0) {
    return -1;  // timeout / geen geldige meting
  }

  // geluidssnelheid ~343 m/s = 0.0343 cm/us; gedeeld door 2 (heen + terug)
  return (duurMicros * 0.0343f) / 2.0f;
}

// -----------------------------------------------------------------
// Setup
// -----------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Verbinden met wifi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Verbonden! IP-adres: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin(MDNS_NAAM)) {
    Serial.print("Ook bereikbaar via: http://");
    Serial.print(MDNS_NAAM);
    Serial.println(".local");
  }

  // Hoofdpagina
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });

  // Data-endpoint: laatste meting als JSON, {"afstand_cm": 23.4}
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request) {
    char json[64];
    snprintf(json, sizeof(json), "{\"afstand_cm\": %.1f}", huidigeAfstandCm);
    request->send(200, "application/json", json);
  });

  server.begin();
}

// -----------------------------------------------------------------
// Loop: elke METINGSINTERVAL_MS een nieuwe meting nemen.
// De webserver zelf draait asynchroon op de achtergrond (geen
// aparte code nodig in loop() daarvoor).
// -----------------------------------------------------------------
void loop() {
  unsigned long nu = millis();
  if (nu - laatsteMeting >= METINGSINTERVAL_MS) {
    laatsteMeting = nu;
    float afstand = meetAfstandCm();
    if (afstand > 0) {
      huidigeAfstandCm = afstand;
    }
    // ongeldige meting (<=0): vorige waarde blijft gewoon staan
  }
}
