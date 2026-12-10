#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <addons/TokenHelper.h>

// ==================================================
// Wi-Fi
// ==================================================

#define WIFI_SSID "motorola edge 40_8185"
#define WIFI_PASSWORD "Prasanna@0666"

// ==================================================
// Firebase
// ==================================================

#define API_KEY "AIzaSyCSuEu8h6-np3924h6iZAUrv-mLrvfjY5A"

#define DATABASE_URL "https://green-corridor-d948f-default-rtdb.firebaseio.com/"

#define USER_EMAIL "cprasanna498@gmail.com"
#define USER_PASSWORD "cprasanna@06"

// ==================================================
// GPS
// ==================================================

TinyGPSPlus gps;

HardwareSerial gpsSerial(2);

// GPS TX -> ESP32 GPIO16
// GPS RX -> ESP32 GPIO17

// ==================================================
// Firebase
// ==================================================

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ==================================================
// Upload timing
// ==================================================

unsigned long lastUpload = 0;

const unsigned long UPLOAD_INTERVAL = 2000;

// ==================================================
// Setup
// ==================================================

void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("=================================");
  Serial.println("AMBULANCE GREEN CORRIDOR");
  Serial.println("GPS + FIREBASE");
  Serial.println("=================================");

  // ==================================================
  // GPS
  // ==================================================

  gpsSerial.begin(
    9600,
    SERIAL_8N1,
    16,
    17
  );

  Serial.println("GPS started!");

  // ==================================================
  // Wi-Fi
  // ==================================================

  Serial.println();
  Serial.print("Connecting to WiFi");

  WiFi.mode(WIFI_STA);

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  int wifiAttempts = 0;

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");

    wifiAttempts++;

    if (wifiAttempts >= 40)
    {
      Serial.println();
      Serial.println("WiFi connection FAILED!");

      Serial.print("WiFi status: ");
      Serial.println(WiFi.status());

      return;
    }
  }

  Serial.println();
  Serial.println("WiFi connected!");

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // ==================================================
  // Firebase
  // ==================================================

  Serial.println();
  Serial.println("Starting Firebase...");

  config.api_key = API_KEY;

  config.database_url = DATABASE_URL;

  auth.user.email = USER_EMAIL;

  auth.user.password = USER_PASSWORD;

  config.token_status_callback = tokenStatusCallback;

  Firebase.reconnectNetwork(true);

  fbdo.setBSSLBufferSize(
    4096,
    1024
  );

  Firebase.begin(
    &config,
    &auth
  );

  Serial.println("Firebase started!");

  Serial.println();
  Serial.println("Waiting for Firebase...");
}

// ==================================================
// Main Loop
// ==================================================

void loop()
{
  // ==================================================
  // Read GPS continuously
  // ==================================================

  while (gpsSerial.available() > 0)
  {
    gps.encode(
      gpsSerial.read()
    );
  }

  // ==================================================
  // Check GPS location
  // ==================================================

  if (gps.location.isValid())
  {
    double latitude = gps.location.lat();

    double longitude = gps.location.lng();

    Serial.println();
    Serial.println("-------------------------------");

    Serial.print("GPS Latitude: ");
    Serial.println(latitude, 6);

    Serial.print("GPS Longitude: ");
    Serial.println(longitude, 6);

    // ==================================================
    // Upload every 2 seconds
    // ==================================================

    if (
      Firebase.ready() &&
      millis() - lastUpload >= UPLOAD_INTERVAL
    )
    {
      lastUpload = millis();

      // ==================================================
      // Latitude
      // ==================================================

      if (
        Firebase.RTDB.setDouble(
          &fbdo,
          "/ambulance/latitude",
          latitude
        )
      )
      {
        Serial.println("Latitude uploaded!");
      }
      else
      {
        Serial.print("Latitude FAILED: ");
        Serial.println(fbdo.errorReason());
      }

      // ==================================================
      // Longitude
      // ==================================================

      if (
        Firebase.RTDB.setDouble(
          &fbdo,
          "/ambulance/longitude",
          longitude
        )
      )
      {
        Serial.println("Longitude uploaded!");
      }
      else
      {
        Serial.print("Longitude FAILED: ");
        Serial.println(fbdo.errorReason());
      }

      // ==================================================
      // Ambulance ONLINE
      // ==================================================

      if (
        Firebase.RTDB.setBool(
          &fbdo,
          "/ambulance/online",
          true
        )
      )
      {
        Serial.println("Ambulance ONLINE");
      }
      else
      {
        Serial.print("Online status FAILED: ");
        Serial.println(fbdo.errorReason());
      }

      // ==================================================
      // Firebase server timestamp
      // ==================================================

      if (
        Firebase.RTDB.setTimestamp(
          &fbdo,
          "/ambulance/lastUpdate"
        )
      )
      {
        Serial.println("Last update timestamp uploaded!");
      }
      else
      {
        Serial.print("Timestamp FAILED: ");
        Serial.println(fbdo.errorReason());
      }

      Serial.println("Firebase update completed!");
    }
  }
  else
  {
    Serial.println("Waiting for GPS location...");
  }

  // ==================================================
  // Check Wi-Fi
  // ==================================================

  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println();
    Serial.println("WiFi disconnected!");
    Serial.println("Trying to reconnect...");

    WiFi.reconnect();

    delay(2000);
  }

  delay(500);
}
