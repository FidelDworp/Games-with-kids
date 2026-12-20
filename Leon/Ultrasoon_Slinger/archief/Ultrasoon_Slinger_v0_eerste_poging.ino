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
*/

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>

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
// Ingebouwde webpagina: cijfer + live curve (Chart.js), pollt /data
// -----------------------------------------------------------------
const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="nl">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Ultrasoon-Slinger &mdash; Live Meting</title>
<script src="https://cdnjs.cloudflare.com/ajax/libs/Chart.js/4.4.1/chart.umd.js"></script>
<style>
  :root{
    --bg:#10161d; --panel:#1a222c; --line:#2c3948;
    --text:#e7edf3; --muted:#7d8ea1; --accent:#4fb0d9;
  }
  body{
    margin:0; background:var(--bg); color:var(--text);
    font-family:"Segoe UI",sans-serif; padding:24px;
  }
  h1{ font-size:18px; margin:0 0 4px; }
  p.sub{ color:var(--muted); font-size:13px; margin:0 0 20px; }
  .value{
    font-size:48px; font-weight:700; color:var(--accent);
    font-family:monospace; margin-bottom:20px;
  }
  .value span{ font-size:20px; color:var(--muted); }
  .panel{
    background:var(--panel); border:1px solid var(--line);
    border-radius:10px; padding:16px; max-width:800px;
  }
  canvas{ max-width:100%; }
</style>
</head>
<body>
<h1>Ultrasoon-Slinger &mdash; Live Meting</h1>
<p class="sub">Afstand tussen sensor en slingerend voorwerp, elke ~150ms ververst.</p>
<div class="value" id="waarde">-- <span>cm</span></div>
<div class="panel">
  <canvas id="grafiek" height="120"></canvas>
</div>

<script>
const MAX_PUNTEN = 150; // hoeveel punten er in het venster op het scherm blijven

const ctx = document.getElementById('grafiek').getContext('2d');
const chart = new Chart(ctx, {
  type: 'line',
  data: {
    labels: [],
    datasets: [{
      label: 'Afstand (cm)',
      data: [],
      borderColor: '#4fb0d9',
      borderWidth: 2,
      pointRadius: 0,
      tension: 0.15
    }]
  },
  options: {
    animation: false,
    scales: {
      x: { display: false },
      y: {
        title: { display:true, text:'cm', color:'#7d8ea1' },
        ticks:{ color:'#7d8ea1' },
        grid:{ color:'#2c3948' }
      }
    },
    plugins: { legend: { display:false } }
  }
});

let teller = 0;

async function haalMetingOp() {
  try {
    const resp = await fetch('/data');
    const json = await resp.json();
    const afstand = json.afstand_cm;

    document.getElementById('waarde').innerHTML = afstand.toFixed(1) + ' <span>cm</span>';

    chart.data.labels.push(teller++);
    chart.data.datasets[0].data.push(afstand);

    if (chart.data.labels.length > MAX_PUNTEN) {
      chart.data.labels.shift();
      chart.data.datasets[0].data.shift();
    }
    chart.update();
  } catch (e) {
    // meting gemist: gewoon bij de volgende poging opnieuw proberen
  }
}

setInterval(haalMetingOp, 150);
</script>
</body>
</html>
)HTML";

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
