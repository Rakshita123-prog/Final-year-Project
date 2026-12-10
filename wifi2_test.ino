#include <WiFi.h>

#define WIFI_SSID "moto g64 5G_2358"
#define WIFI_PASSWORD "rakshu@123"

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("Starting WiFi test...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(1000);

  Serial.print("Connecting to WiFi");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;

  while (WiFi.status() != WL_CONNECTED && attempts < 40)
  {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("================================");
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.println("================================");
  }
  else
  {
    Serial.println("================================");
    Serial.println("WiFi connection FAILED!");
    Serial.print("WiFi status: ");
    Serial.println(WiFi.status());
    Serial.println("================================");
  }
}

void loop()
{
}