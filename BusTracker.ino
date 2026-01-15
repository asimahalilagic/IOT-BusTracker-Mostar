#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <TinyGPS++.h>
#include <WiFiUdp.h>
#include <NTPClient.h>

// Token helper za Firebase
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// WiFi credentials
#define WIFI_SSID "iPhone od: Asima"
#define WIFI_PASSWORD "12344321"

// Firebase config
#define API_KEY "AIzaSyAhXCEu99xEAbOhWcXgjeThGXCIUJf93WI"
#define DATABASE_URL "https://bustracking-d74a5-default-rtdb.firebaseio.com"

// Firebase objekti
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// GPS objekat
TinyGPSPlus gps;
HardwareSerial gpsSerial(2); // RX=16, TX=17

// NTP za timestamp
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 3600, 60000); // GMT+1, update svake minute

// Token flag
bool signupOK = false;

void setup() {
  
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  // WiFi connection
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());

  // NTP start
  timeClient.begin();
  timeClient.update();

  // Firebase config
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.token_status_callback = tokenStatusCallback;
  config.max_token_generation_retry = 5;

  // Anonymous Firebase signup
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase sign-up OK");
    signupOK = true;
  } else {
    Serial.printf("Firebase sign-up failed: %s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Firebase initialized");
}

void loop() {
  // Čitanje GPS podataka
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // Provjera da li je Firebase spreman i GPS validan
  if (Firebase.ready() && signupOK && gps.location.isValid()) {
    float latitude = gps.location.lat();
    float longitude = gps.location.lng();
    float speedKph = gps.speed.kmph();
    float hdop = gps.hdop.hdop();
    int sats = gps.satellites.value();

    // Update vremena
    timeClient.update();
    unsigned long epochTime = timeClient.getEpochTime();

    // Slanje u Firebase
    if (!Firebase.RTDB.setFloat(&fbdo, "bus/latitude", latitude))
      Serial.println("Error latitude: " + fbdo.errorReason());
    if (!Firebase.RTDB.setFloat(&fbdo, "bus/longitude", longitude))
      Serial.println("Error longitude: " + fbdo.errorReason());
    if (!Firebase.RTDB.setFloat(&fbdo, "bus/speed", speedKph))
      Serial.println("Error speed: " + fbdo.errorReason());
    if (!Firebase.RTDB.setFloat(&fbdo, "bus/hdop", hdop))
      Serial.println("Error HDOP: " + fbdo.errorReason());
    if (!Firebase.RTDB.setInt(&fbdo, "bus/satellites", sats))
      Serial.println("Error satellites: " + fbdo.errorReason());
    if (!Firebase.RTDB.setInt(&fbdo, "bus/timestamp", epochTime))
      Serial.println("Error timestamp: " + fbdo.errorReason());

    // Serial output za praćenje
    Serial.printf("Lat: %.6f, Lng: %.6f, Speed: %.2f km/h, HDOP: %.2f, Sat: %d, Time: %lu\n",
                  latitude, longitude, speedKph, hdop, sats, epochTime);
  } else {
    Serial.println("Čekam GPS signal ili Firebase nije spreman...");
  }

  delay(1000);
}
