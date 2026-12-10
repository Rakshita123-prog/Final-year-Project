#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>

#define WIFI_SSID "motorola edge 40_8185"
#define WIFI_PASSWORD "Prasanna@0666"

#define API_KEY "AIzaSyCSuEu8h6-np3924h6iZAUrv-mLrvfjY5A"
#define DATABASE_URL "https://green-corridor-d948f-default-rtdb.firebaseio.com/"

#define USER_EMAIL "cprasanna498@gmail.com"
#define USER_PASSWORD "cprasanna@06"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("Starting ESP32...");

  // ---------------- WiFi ----------------

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // ---------------- Firebase ----------------

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Firebase Authentication account
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  // Show authentication status
  config.token_status_callback = tokenStatusCallback;

  // Network reconnect
  Firebase.reconnectNetwork(true);

  // SSL buffer
  fbdo.setBSSLBufferSize(4096, 1024);

  Serial.println("Starting Firebase...");

  Firebase.begin(&config, &auth);

  Serial.println("Firebase.begin() completed!");
}

void loop()
{
  if (Firebase.ready())
  {
    Serial.println("Firebase READY!");

    if (Firebase.RTDB.setInt(&fbdo, "/test/value", 123))
    {
      Serial.println("Firebase WRITE SUCCESS!");
    }
    else
    {
      Serial.print("Firebase WRITE FAILED: ");
      Serial.println(fbdo.errorReason());
    }

    delay(5000);
  }
  else
  {
    Serial.println("Firebase not ready yet...");
    delay(2000);
  }
}