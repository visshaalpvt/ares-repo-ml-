#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>

const char* ssid = "12";
const char* password = "12345678";

const int greenLedPin = D1; 
const int redLedPin   = D2; 

String ESP_ID = "FireExtinguisher-1";

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);

  pinMode(greenLedPin, OUTPUT);
  pinMode(redLedPin, OUTPUT);

  digitalWrite(greenLedPin, HIGH);  
  digitalWrite(redLedPin, LOW);     

  connectWiFi();
}

void loop() {

  // Reconnect if WiFi drops
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected. Reconnecting...");
    connectWiFi();
  }

  WiFiClient client;
  HTTPClient http;

  Serial.println("Checking dashboard...");

  if (http.begin(client, "http://10.202.253.93/check_alert")) {
    
    http.setTimeout(5000);  // 5 sec timeout
    int httpCode = http.GET();

    if (httpCode > 0) {
      Serial.print("HTTP Code: ");
      Serial.println(httpCode);

      if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        payload.trim();   // Remove newline/spaces

        Serial.println("Dashboard message: " + payload);

        if (payload == "FIRE") {
          digitalWrite(redLedPin, HIGH);
        } else {
          digitalWrite(redLedPin, LOW);
        }
      }
    } else {
      Serial.print("HTTP Request failed: ");
      Serial.println(http.errorToString(httpCode));
    }

    http.end();
  }

  delay(2000);
}