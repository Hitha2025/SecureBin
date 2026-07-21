#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <TinyGPS++.h>

// ------------------ PINS ------------------
#define TRIG_PIN 5
#define ECHO_PIN 18
#define VIB_PIN 4

// ------------------ WIFI ------------------
const char* ssid = "xxxxxx";
const char* password = "xxxxx";

// ------------------ FIREBASE ------------------
String firebaseURL = "https://binnew-default-rtdb.firebaseio.com/bin/bin1.json";

// ------------------ THRESHOLD ------------------
float FULL_THRESHOLD = 16.0; // FULL if <= 16 cm

// ------------------ GPS ------------------
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

float latitude = 0.0;
float longitude = 0.0;

// ------------------ TAMPER ------------------
bool tamperActive = false;
unsigned long tamperStartTime = 0;

// ------------------ FUNCTIONS ------------------

void connectWiFi() {
WiFi.begin(ssid, password);
Serial.print("Connecting");

while (WiFi.status() != WL_CONNECTED) {
delay(500);
Serial.print(".");
}

Serial.println("\nWiFi Connected");
}

// -------- ULTRASONIC DISTANCE --------
float getDistance() {
float total = 0;
int samples = 5;

for (int i = 0; i < samples; i++) {

digitalWrite(TRIG_PIN, LOW);
delayMicroseconds(2);

digitalWrite(TRIG_PIN, HIGH);
delayMicroseconds(10);

digitalWrite(TRIG_PIN, LOW);

long duration = pulseIn(ECHO_PIN, HIGH, 30000);

if (duration > 0) {
float distance = duration * 0.034 / 2;
total += distance;
}

delay(10);
}

return total / samples;
}

// ------------------ SETUP ------------------
void setup() {
Serial.begin(115200);

pinMode(TRIG_PIN, OUTPUT);
pinMode(ECHO_PIN, INPUT);
pinMode(VIB_PIN, INPUT);

gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

connectWiFi();
}

// ------------------ LOOP ------------------
void loop() {

// -------- GPS --------
while (gpsSerial.available() > 0) {
gps.encode(gpsSerial.read());
}

if (gps.location.isValid()) {
latitude = gps.location.lat();
longitude = gps.location.lng();
}

// -------- DISTANCE --------
float distance = getDistance();

// -------- BIN STATUS --------
bool binFull = false;

if (distance <= FULL_THRESHOLD) {
binFull = true;
Serial.println("🚨 BIN FULL");
} else {
binFull = false;
Serial.println("✅ BIN NOT FULL");
}

Serial.print("Distance: ");
Serial.println(distance);

// -------- TAMPER --------
int vibrationState = digitalRead(VIB_PIN);

if (vibrationState == HIGH) {
tamperActive = true;
tamperStartTime = millis();
Serial.println("⚠️ TAMPER DETECTED");
}

if (tamperActive && millis() - tamperStartTime > 3000) {
tamperActive = false;
}

Serial.print("Tamper: ");
Serial.println(tamperActive ? "YES" : "NO");

// -------- GOOGLE MAP LINK --------
String googleLink = "https://www.google.com/maps?q=" +
String(latitude, 6) + "," +
String(longitude, 6);

// -------- SEND TO FIREBASE --------
if (WiFi.status() == WL_CONNECTED) {

HTTPClient http;
http.begin(firebaseURL);
http.addHeader("Content-Type", "application/json");

StaticJsonDocument<300> doc;

doc["binFull"] = binFull;
doc["distance"] = distance;
doc["tamper"] = tamperActive;
doc["latitude"] = latitude;
doc["longitude"] = longitude;
doc["locationLink"] = googleLink;
doc["lastUpdated"][".sv"] = "timestamp";

String jsonData;
serializeJson(doc, jsonData);

Serial.println("Sending JSON:");
Serial.println(jsonData);

int response = http.PUT(jsonData);

Serial.print("Firebase Response: ");
Serial.println(response);

http.end();
}

delay(2000);
}
