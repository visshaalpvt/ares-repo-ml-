/*
 *  ESP8266 Fire Extinguisher Controller
 *  ------------------------------------
 *  Polls ESP32 /check_alert every 2 seconds.
 *  - "FIRE" → activates relay/pump + RED LED
 *  - "OK"   → deactivates relay/pump + GREEN LED
 *
 *  Wiring:
 *    D1 (GPIO 5)  → Relay / Water Pump (active HIGH)
 *    D5 (GPIO 14) → Green LED (anode) → 220Ω → GND
 *    D6 (GPIO 12) → Red   LED (anode) → 220Ω → GND
 */

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

/* ================= WIFI ================= */
const char* ssid     = "12";            // same network as ESP32
const char* password = "12345678";

/* ================= ESP32 SERVER ================= */
// ⚠️ Change this to your ESP32's IP address shown in Serial Monitor
const char* esp32IP = "192.168.1.100";

/* ================= PINS ================= */
#define RELAY_PIN   5    // D1 — relay / pump
#define GREEN_LED   14   // D5 — status OK
#define RED_LED     12   // D6 — fire alert

/* ================= TIMING ================= */
unsigned long lastPoll    = 0;
const unsigned long pollInterval = 2000;  // 2 seconds

/* ================= STATE ================= */
bool extinguishing = false;

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);
  delay(100);

  // Pin modes
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED,   OUTPUT);

  // Default state: safe
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(GREEN_LED, HIGH);   // green ON = all clear
  digitalWrite(RED_LED,   LOW);

  // Connect to WiFi
  WiFi.begin(ssid, password);
  Serial.print("ESP8266 connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Connected! IP: " + WiFi.localIP().toString());
}

/* ================= POLL ESP32 ================= */
void pollAlert() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClient client;
  HTTPClient http;

  String url = "http://" + String(esp32IP) + "/check_alert";
  http.begin(client, url);
  int httpCode = http.GET();

  if (httpCode == 200) {
    String payload = http.getString();
    payload.trim();

    Serial.print("Alert state: ");
    Serial.println(payload);

    if (payload == "FIRE") {
      // ── FIRE DETECTED ──
      if (!extinguishing) {
        Serial.println("🔥 FIRE! Activating extinguisher...");
        extinguishing = true;
      }
      digitalWrite(RELAY_PIN, HIGH);   // pump ON
      digitalWrite(RED_LED,   HIGH);   // red ON
      digitalWrite(GREEN_LED, LOW);    // green OFF

    } else {
      // ── ALL CLEAR ──
      if (extinguishing) {
        Serial.println("✅ Fire cleared. Stopping extinguisher.");
        extinguishing = false;
      }
      digitalWrite(RELAY_PIN, LOW);    // pump OFF
      digitalWrite(RED_LED,   LOW);    // red OFF
      digitalWrite(GREEN_LED, HIGH);   // green ON
    }
  } else {
    Serial.print("HTTP error: ");
    Serial.println(httpCode);
    // On connection failure, keep current state (don't turn off pump mid-fire)
  }

  http.end();
}

/* ================= LOOP ================= */
void loop() {
  if (millis() - lastPoll >= pollInterval) {
    pollAlert();
    lastPoll = millis();
  }
}
