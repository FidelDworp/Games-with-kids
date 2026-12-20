/*
  Ultrasoon-Slinger Experiment - Leon's ESP32 Lab
  =================================================
  Basisversie (v0): continue afstandsmeting met de HC-SR04, live
  weergave op een ingebouwde webpagina (cijfers + curve).

  Nog GEEN periode-/dempingsanalyse - dat rekenwerk doet Leon zelf
  op basis van de grafiek / gedownloade data, in een latere stap.

  Bedrading HC-SR04 (ultrasoon, 4cm-4m): zie Ultrasoon_ESP32_bedrading.svg
    HC-SR04 VCC  -> ESP32 5V (VIN)
    HC-SR04 GND  -> ESP32 GND
    HC-SR04 TRIG -> ESP32 GPIO5   (rechtstreeks, 3.3V uit de ESP32 is prima)
    HC-SR04 ECHO -> spanningsdeler (R1=1k, R2=2k) -> ESP32 GPIO18
                    (ECHO geeft 5V terug, de deler brengt dit naar ~3.3V)

  Bedrading Sharp GP2Y0A710K0F (infrarood, 100cm-550cm):
    Sharp VCC -> ESP32 5V (VIN)   (bij voorkeur met 10uF condensator VCC-GND vlak bij sensor)
    Sharp GND -> ESP32 GND
    Sharp Vo  -> ESP32 GPIO36 / VP  (rechtstreeks, output blijft <3.3V, geen deler nodig)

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
const int SHARP_PIN = 36;  // VP, ADC1_CH0

// ---- Hoe vaak een nieuwe meting nemen ----
const unsigned long METINGSINTERVAL_MS = 150;  // elke 150 ms
unsigned long laatsteMeting = 0;

float huidigeAfstandHcCm = 0;     // laatst geldige HC-SR04 meting
float huidigeAfstandIrCm = 0;     // laatst geldige Sharp-meting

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
// Eén afstandsmeting met de Sharp GP2Y0A710K0F, resultaat in cm.
// Formule uit de Sharp-datasheet (zelfde als de SharpIR-library):
//   afstand_cm = 1 / ((spanning_mV - 1125) / 137500)
// Geldig bereik: ongeveer 100cm tot 550cm.
// Geeft -1 terug bij een ongeldige/buiten-bereik meting.
// -----------------------------------------------------------------
float meetAfstandIrCm() {
  // analogReadMilliVolts geeft een gekalibreerde spanning in mV terug
  // (nauwkeuriger dan zelf de ruwe ADC-waarde omrekenen)
  uint32_t spanningMv = analogReadMilliVolts(SHARP_PIN);

  if (spanningMv <= 1125) {
    return -1;  // buiten bereik (te ver weg, of ongeldige meting)
  }

  float afstand = 137500.0f / (float(spanningMv) - 1125.0f);

  if (afstand < 100.0f || afstand > 550.0f) {
    return -1;  // buiten het officiële meetbereik van de sensor
  }

  return afstand;
}

// -----------------------------------------------------------------
// Setup
// -----------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);

  // ADC instellen voor de Sharp-sensor: 12-bit, 0-3.3V bereik
  analogReadResolution(12);
  analogSetPinAttenuation(SHARP_PIN, ADC_11db);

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

  // Data-endpoint: laatste metingen als JSON,
  // {"afstand_hc_cm": 23.4, "afstand_ir_cm": 187.2}
  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request) {
    char json[96];
    snprintf(json, sizeof(json),
             "{\"afstand_hc_cm\": %.1f, \"afstand_ir_cm\": %.1f}",
             huidigeAfstandHcCm, huidigeAfstandIrCm);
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

    float afstandHc = meetAfstandCm();
    if (afstandHc > 0) {
      huidigeAfstandHcCm = afstandHc;
    }

    float afstandIr = meetAfstandIrCm();
    if (afstandIr > 0) {
      huidigeAfstandIrCm = afstandIr;
    }
    // ongeldige metingen (<=0): vorige waarde blijft gewoon staan
  }
}
