# Oefeningen met Leon (en Claude)

Kleine projecten die opa Filip (FiDel) in de zomer van 2026 met kleinzoon Leon (14) opzette, met hulp van Claude. Ze zijn bedoeld om te leren werken met een ESP32 en met meten, grafieken en regeltechniek. Wie verder wil gaan (bv. Maarten), pikt hier in waar Leon gestopt is.

| Project | Wat | Map |
|---|---|---|
| 1. Ultrasoon-Slinger | ESP32 + HC-SR04 meet de afstand tot een slinger, live grafiek op een webpagina | [`Ultrasoon_Slinger/`](Ultrasoon_Slinger/) |
| 2. Dubbele afstandssensor | Zelfde opstelling met een tweede sensor (Sharp GP2Y0A710K0F, infrarood, 1–5,5 m) | [`Dubbele_Afstand-Sensor/`](Dubbele_Afstand-Sensor/) |
| 3. ECO Digital Twin | Simulator in de browser van de pompregeling van de zonnecollector (ECO-boiler), om met PID-instellingen te spelen | [`ECO_Digital_Twin/`](ECO_Digital_Twin/) |

## 1. Ultrasoon-Slinger

- [`Ultrasoon_Slinger_README.html`](Ultrasoon_Slinger/Ultrasoon_Slinger_README.html): uitleg, benodigdheden, theorie (periode en demping).
- [`Ultrasoon_Slinger_v0/`](Ultrasoon_Slinger/Ultrasoon_Slinger_v0/): de sketch (`.ino`) met de webpagina in `index_html.h`. Open de map in de Arduino IDE; beide bestanden verschijnen als tabbladen.
- `Ultrasoon_ESP32_bedrading.svg` / `.jpg`: de bedrading. **ECHO geeft 5 V**: altijd via de spanningsdeler (1 kΩ / 2 kΩ) naar GPIO18.
- `archief/`: de eerste poging in één bestand. Die compileert niet goed, omdat de Arduino IDE struikelt over JavaScript in de HTML-tekst. Daarom staat de webpagina nu apart in `index_html.h`.

## 2. Dubbele afstandssensor

- [`Dubbele_Afstand-Sensor/`](Dubbele_Afstand-Sensor/): sketch + `index_html.h`, en het bedradingsschema (`.svg` / `.jpg`). De Sharp-sensor gaat rechtstreeks naar GPIO36 (VP); zijn uitgang blijft onder 3,3 V.

## 3. ECO Digital Twin

- [`ECO_Digital_Twin.html`](ECO_Digital_Twin/ECO_Digital_Twin.html): de simulator (opent in elke browser, ook via [GitHub Pages](https://fideldworp.github.io/Games-with-kids/Leon/ECO_Digital_Twin/ECO_Digital_Twin.html)).
- [`ECO_Digital_Twin_README.html`](ECO_Digital_Twin/ECO_Digital_Twin_README.html): theorie en achtergrond van de echte installatie.
- `algoritme_samenvatting.txt`: de regel-logica van de pomp in het kort (vroegstart, opwarmen, PID-regime, afbouw, stop).

## Goed om te weten

- **Wi-Fi:** in de sketches staan `JOUW_WIFI_SSID` en `JOUW_WIFI_WACHTWOORD`. Vul daar je eigen thuiswifi in voor je uploadt, en zet je wachtwoord nooit terug op GitHub.
- **Board:** deze projecten gebruiken een gewone ESP32 WROOM DevKit ("ESP32 Dev Module"), niet de ESP32-C6 van de domotica.
- **Libraries:** ESPAsyncWebServer en AsyncTCP (by ESP32Async).
- **Meer lezen over de HC-SR04:** [Les 7: afstand meten met ultrasoon geluid](https://arduino-lessen.nl/les/afstand-meten-met-de-hcsr04-ultrasoon-sensor-op-arduino).
- Alle spelletjes met de kleinkinderen: [overzicht](https://fideldworp.github.io/Games-with-kids/index_repo.html).
