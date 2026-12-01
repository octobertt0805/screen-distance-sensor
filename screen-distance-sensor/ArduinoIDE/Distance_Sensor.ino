#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>

const char* WIFI_SSID = "wifi_name";
const char* WIFI_PASSWORD = "********";

String GAS_URL = "https://script.google.com/macros/s/AKfycbxBedUSqwA_uQ51ADQ-ZwUKxPKAFsFqqkQX04CvXRcfmucpsw6DudVzWGmZ6hvwW_4W3A/exec";

const int trigPin = D5;    // GPIO14
const int echoPin = D6;    // GPIO12
const int buzzerPin = D7;  // GPIO13

const int MIN_DISTANCE = 50;
const bool BUZZER_ACTIVE_LOW = false;
const bool USE_TONE = true;
const int TONE_FREQ = 2000;

const unsigned long BEEP_ON_MS = 120;   
const unsigned long BEEP_OFF_MS = 380;  
unsigned long lastBeepToggleTime = 0;
bool buzzerState = false;

unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = 5000; 

void setBuzzer(bool active) {
  if (USE_TONE) {
    if (active) tone(buzzerPin, TONE_FREQ);
    else noTone(buzzerPin);
  } else {
    int level = active ? (BUZZER_ACTIVE_LOW ? LOW : HIGH)
                       : (BUZZER_ACTIVE_LOW ? HIGH : LOW);
    digitalWrite(buzzerPin, level);
  }
}

void updateShortBeep(bool shouldAlert) {
  if (!shouldAlert) {
    if (buzzerState) {
      buzzerState = false;
      setBuzzer(false);
    }
    return;
  }

  unsigned long now = millis();
  unsigned long waitTime = buzzerState ? BEEP_ON_MS : BEEP_OFF_MS;

  if (now - lastBeepToggleTime >= waitTime) {
    lastBeepToggleTime = now;
    buzzerState = !buzzerState;
    setBuzzer(buzzerState);
  }
}

void sendToGoogleSheets(int distance, String status) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi Disconnected!");
    return;
  }

  std::unique_ptr<BearSSL::WiFiClientSecure> client(new BearSSL::WiFiClientSecure);
  client->setInsecure();

  HTTPClient https;
  String fullUrl = GAS_URL + "?distance=" + String(distance) + "&status=" + status;

  Serial.print("Sending to Google Sheets... ");
  https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  
  if (https.begin(*client, fullUrl)) {
    int httpCode = https.GET();
    if (httpCode > 0) {
      String payload = https.getString();
      Serial.print("HTTP Code: ");
      Serial.print(httpCode);
      Serial.print(" | Response: ");
      Serial.println(payload);
    } else {
      Serial.print("Error: ");
      Serial.println(https.errorToString(httpCode));
    }
    https.end();
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  setBuzzer(false);

  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected! IP: " + WiFi.localIP().toString());
}

void loop() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  int distance = duration * 0.034 / 2;

  bool isAlert = false;

  Serial.print("Distance: ");
  if (duration == 0 || distance <= 0) {
    Serial.println("Out of range");
  } else {
    Serial.print(distance);
    Serial.print(" cm");

    String currentStatus = "SAFE";
    if (distance < MIN_DISTANCE) {
      Serial.println(" -> ALERT (< 50 cm)");
      isAlert = true;
      currentStatus = "ALERT";
    } else {
      Serial.println(" -> SAFE");
    }

    if (millis() - lastSendTime >= SEND_INTERVAL) {
      lastSendTime = millis();
      sendToGoogleSheets(distance, currentStatus);
    }
  }

  updateShortBeep(isAlert);
  delay(50);
}