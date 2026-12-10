#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <math.h>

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
// Firebase Objects
// ==================================================

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ==================================================
// Traffic Signal LEDs
// ==================================================

#define RED_LED 25
#define YELLOW_LED 26
#define GREEN_LED 27

// ==================================================
// SIGNAL LOCATION
// ==================================================

// TEMPORARY TEST LOCATION
// Change these later to your actual signal/junction GPS coordinates.

double signalLat = 13.012774;
double signalLon = 77.704010;

// ==================================================
// Distance threshold
// ==================================================

const double GREEN_DISTANCE = 50.0;

// ==================================================
// Variables
// ==================================================

double ambulanceLat = 0.0;
double ambulanceLon = 0.0;

double distanceToSignal = 0.0;

bool ambulanceNear = false;

unsigned long lastCheck = 0;

const unsigned long CHECK_INTERVAL = 2000;

// ==================================================
// Calculate Distance
// ==================================================

double calculateDistance(
  double lat1,
  double lon1,
  double lat2,
  double lon2
)
{
  const double R = 6371000.0;

  double dLat =
    (lat2 - lat1) * PI / 180.0;

  double dLon =
    (lon2 - lon1) * PI / 180.0;

  double a =
    sin(dLat / 2) *
    sin(dLat / 2) +

    cos(lat1 * PI / 180.0) *
    cos(lat2 * PI / 180.0) *

    sin(dLon / 2) *
    sin(dLon / 2);

  double c =
    2 * atan2(
      sqrt(a),
      sqrt(1 - a)
    );

  return R * c;
}

// ==================================================
// RED SIGNAL
// ==================================================

void setRed()
{
  digitalWrite(RED_LED, HIGH);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  Serial.println("SIGNAL = RED");
}

// ==================================================
// GREEN SIGNAL
// ==================================================

void setGreen()
{
  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);

  Serial.println("SIGNAL = GREEN");
}

// ==================================================
// Setup
// ==================================================

void setup()
{
  Serial.begin(115200);

  delay(1000);

  Serial.println();
  Serial.println("=================================");
  Serial.println("TRAFFIC SIGNAL ESP32");
  Serial.println("GREEN CORRIDOR SYSTEM");
  Serial.println("=================================");

  // ==================================================
  // LED setup
  // ==================================================

  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  // Start with RED

  setRed();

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

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);

    Serial.print(".");

    attempts++;

    if (attempts >= 40)
    {
      Serial.println();
      Serial.println("WiFi connection FAILED!");

      return;
    }
  }

  Serial.println();

  Serial.println("WiFi connected!");

  Serial.print("IP address: ");

  Serial.println(
    WiFi.localIP()
  );

  // ==================================================
  // Firebase
  // ==================================================

  Serial.println();

  Serial.println("Starting Firebase...");

  config.api_key =
    API_KEY;

  config.database_url =
    DATABASE_URL;

  auth.user.email =
    USER_EMAIL;

  auth.user.password =
    USER_PASSWORD;

  config.token_status_callback =
    tokenStatusCallback;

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
  // Check Wi-Fi
  // ==================================================

  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("WiFi disconnected!");

    WiFi.reconnect();

    delay(2000);

    return;
  }

  // ==================================================
  // Check every 2 seconds
  // ==================================================

  if (
    millis() - lastCheck <
    CHECK_INTERVAL
  )
  {
    return;
  }

  lastCheck = millis();

  // ==================================================
  // Check Firebase
  // ==================================================

  if (!Firebase.ready())
  {
    Serial.println("Firebase not ready...");

    return;
  }

  // ==================================================
  // Read Ambulance Latitude
  // ==================================================

  if (
    Firebase.RTDB.getDouble(
      &fbdo,
      "/ambulance/latitude"
    )
  )
  {
    ambulanceLat =
      fbdo.doubleData();
  }
  else
  {
    Serial.print(
      "Latitude read failed: "
    );

    Serial.println(
      fbdo.errorReason()
    );

    return;
  }

  // ==================================================
  // Read Ambulance Longitude
  // ==================================================

  if (
    Firebase.RTDB.getDouble(
      &fbdo,
      "/ambulance/longitude"
    )
  )
  {
    ambulanceLon =
      fbdo.doubleData();
  }
  else
  {
    Serial.print(
      "Longitude read failed: "
    );

    Serial.println(
      fbdo.errorReason()
    );

    return;
  }

  // ==================================================
  // Calculate Distance
  // ==================================================

  distanceToSignal =
    calculateDistance(
      ambulanceLat,
      ambulanceLon,
      signalLat,
      signalLon
    );

  Serial.println();
  Serial.println(
    "-------------------------------"
  );

  Serial.print(
    "Ambulance Latitude: "
  );

  Serial.println(
    ambulanceLat,
    6
  );

  Serial.print(
    "Ambulance Longitude: "
  );

  Serial.println(
    ambulanceLon,
    6
  );

  Serial.print(
    "Distance to signal: "
  );

  Serial.print(
    distanceToSignal
  );

  Serial.println(" meters");

  // ==================================================
  // AMBULANCE APPROACHING
  // ==================================================

  if (
    distanceToSignal <=
    GREEN_DISTANCE
  )
  {
    // Ambulance is near

    if (!ambulanceNear)
    {
      Serial.println();
      Serial.println(
        "AMBULANCE ENTERED 50m ZONE!"
      );

      Serial.println(
        "Changing signal to GREEN..."
      );
    }

    ambulanceNear = true;

    setGreen();

    // Firebase status

    if (
      Firebase.RTDB.setString(
        &fbdo,
        "/signal1/status",
        "GREEN"
      )
    )
    {
      Serial.println(
        "Firebase: SIGNAL GREEN"
      );
    }
    else
    {
      Serial.print(
        "Firebase error: "
      );

      Serial.println(
        fbdo.errorReason()
      );
    }

    // Signal is active

    Firebase.RTDB.setBool(
      &fbdo,
      "/signal1/online",
      true
    );

    Firebase.RTDB.setTimestamp(
      &fbdo,
      "/signal1/lastUpdate"
    );
  }

  // ==================================================
  // AMBULANCE PASSED
  // ==================================================

  else
  {
    // If ambulance was previously near
    // and now it is more than 50m away

    if (ambulanceNear)
    {
      Serial.println();
      Serial.println(
        "AMBULANCE PASSED SIGNAL!"
      );

      Serial.println(
        "Returning signal to RED..."
      );
    }

    ambulanceNear = false;

    setRed();

    // Firebase status

    if (
      Firebase.RTDB.setString(
        &fbdo,
        "/signal1/status",
        "RED"
      )
    )
    {
      Serial.println(
        "Firebase: SIGNAL RED"
      );
    }
    else
    {
      Serial.print(
        "Firebase error: "
      );

      Serial.println(
        fbdo.errorReason()
      );
    }

    // Signal is active

    Firebase.RTDB.setBool(
      &fbdo,
      "/signal1/online",
      true
    );

    Firebase.RTDB.setTimestamp(
      &fbdo,
      "/signal1/lastUpdate"
    );
  }
}
// #include <WiFi.h>
// #include <Firebase_ESP_Client.h>
// #include <math.h>
// #include <addons/TokenHelper.h>

// // ===============================
// // Wi-Fi
// // ===============================

// #define WIFI_SSID "motorola edge 40_8185"
// #define WIFI_PASSWORD "Prasanna@0666"

// // ===============================
// // Firebase
// // ===============================

// #define API_KEY "AIzaSyCSuEu8h6-np3924h6iZAUrv-mLrvfjY5A"
// #define DATABASE_URL "https://green-corridor-d948f-default-rtdb.firebaseio.com/"

// #define USER_EMAIL "cprasanna498@gmail.com"
// #define USER_PASSWORD "cprasanna@06"

// // ===============================
// // Traffic signal LEDs
// // ===============================

// #define RED_PIN 25
// #define YELLOW_PIN 26
// #define GREEN_PIN 27

// // ===============================
// // Firebase objects
// // ===============================

// FirebaseData fbdo;
// FirebaseAuth auth;
// FirebaseConfig config;

// // ===============================
// // Traffic signal location
// // ===============================

// // TEMPORARY TEST LOCATION
// // Change this later to the actual junction coordinates.

// double signalLat = 13.012774;
// double signalLon = 77.704010;

// // ===============================
// // Haversine formula
// // ===============================

// double calculateDistance(double lat1, double lon1,
//                          double lat2, double lon2)
// {
//   double R = 6371000.0;

//   double dLat = (lat2 - lat1) * PI / 180.0;
//   double dLon = (lon2 - lon1) * PI / 180.0;

//   double a =
//     sin(dLat / 2) * sin(dLat / 2) +
//     cos(lat1 * PI / 180.0) *
//     cos(lat2 * PI / 180.0) *
//     sin(dLon / 2) * sin(dLon / 2);

//   double c = 2 * atan2(sqrt(a), sqrt(1 - a));

//   return R * c;
// }

// // ===============================
// // Setup
// // ===============================

// void setup()
// {
//   Serial.begin(115200);

//   // LED pins
//   pinMode(RED_PIN, OUTPUT);
//   pinMode(YELLOW_PIN, OUTPUT);
//   pinMode(GREEN_PIN, OUTPUT);

//   // Default signal = RED
//   digitalWrite(RED_PIN, HIGH);
//   digitalWrite(YELLOW_PIN, LOW);
//   digitalWrite(GREEN_PIN, LOW);

//   // =============================
//   // Connect Wi-Fi
//   // =============================
// Serial.print("Connecting to WiFi");

// WiFi.mode(WIFI_STA);
// WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

// int attempts = 0;

// while (WiFi.status() != WL_CONNECTED && attempts < 40)
// {
//   delay(500);
//   Serial.print(".");
//   attempts++;
// }

// Serial.println();

// if (WiFi.status() == WL_CONNECTED)
// {
//   Serial.println("WiFi connected!");
//   Serial.print("IP address: ");
//   Serial.println(WiFi.localIP());
// }
// else
// {
//   Serial.println("WiFi connection FAILED!");
//   Serial.print("WiFi status: ");
//   Serial.println(WiFi.status());
// };

//   // =============================
//   // Firebase
//   // =============================

//   config.api_key = API_KEY;
//   config.database_url = DATABASE_URL;

//   auth.user.email = USER_EMAIL;
//   auth.user.password = USER_PASSWORD;

//   config.token_status_callback = tokenStatusCallback;

//   Firebase.reconnectNetwork(true);

//   fbdo.setBSSLBufferSize(4096, 1024);

//   Firebase.begin(&config, &auth);

//   Serial.println("Firebase started!");
// }

// // ===============================
// // Main loop
// // ===============================

// void loop()
// {
//   double ambLat = 0;
//   double ambLon = 0;

//   // =============================
//   // Read ambulance latitude
//   // =============================

//   if (Firebase.ready())
//   {
//     if (Firebase.RTDB.getDouble(
//           &fbdo,
//           "/ambulance/latitude"))
//     {
//       ambLat = fbdo.doubleData();

//       Serial.print("Ambulance Latitude: ");
//       Serial.println(ambLat, 6);
//     }
//     else
//     {
//       Serial.print("Latitude read FAILED: ");
//       Serial.println(fbdo.errorReason());
//       delay(2000);
//       return;
//     }

//     // ===========================
//     // Read ambulance longitude
//     // ===========================

//     if (Firebase.RTDB.getDouble(
//           &fbdo,
//           "/ambulance/longitude"))
//     {
//       ambLon = fbdo.doubleData();

//       Serial.print("Ambulance Longitude: ");
//       Serial.println(ambLon, 6);
//     }
//     else
//     {
//       Serial.print("Longitude read FAILED: ");
//       Serial.println(fbdo.errorReason());
//       delay(2000);
//       return;
//     }

//     // ===========================
//     // Calculate distance
//     // ===========================

//     double distance = calculateDistance(
//       ambLat,
//       ambLon,
//       signalLat,
//       signalLon
//     );

//     Serial.print("Distance to signal: ");
//     Serial.print(distance, 2);
//     Serial.println(" meters");

//     // ===========================
//     // Signal decision
//     // ===========================

//     if (distance < 50)
//     {
//       // GREEN
//       digitalWrite(RED_PIN, LOW);
//       digitalWrite(YELLOW_PIN, LOW);
//       digitalWrite(GREEN_PIN, HIGH);

//       Serial.println("AMBULANCE NEAR!");
//       Serial.println("SIGNAL = GREEN");

//       Firebase.RTDB.setString(
//         &fbdo,
//         "/signal1/status",
//         "GREEN"
//       );
//     }
//     else
//     {
//       // RED
//       digitalWrite(RED_PIN, HIGH);
//       digitalWrite(YELLOW_PIN, LOW);
//       digitalWrite(GREEN_PIN, LOW);

//       Serial.println("AMBULANCE FAR");
//       Serial.println("SIGNAL = RED");

//       Firebase.RTDB.setString(
//         &fbdo,
//         "/signal1/status",
//         "RED"
//       );
//     }

//     Serial.println("-------------------------");
//   }
//   else
//   {
//     Serial.println("Firebase not ready...");
//   }

//   delay(2000);
// }