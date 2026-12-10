
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>

TinyGPSPlus gps;                    // this object will hold the decoded GPS data
HardwareSerial gpsSerial(2);        // ESP32 has multiple serial ports; we use port #2

void setup() {
  Serial.begin(115200);             // this is the connection to your laptop (Serial Monitor)
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17); // this is the connection to the GPS module
}

void loop() {
  while (gpsSerial.available() > 0) {      // "is there new data waiting from the GPS?"
    gps.encode(gpsSerial.read());          // feed each incoming byte to the decoder
    if (gps.location.isUpdated()) {        // "did the decoder just finish a new valid reading?"
      Serial.print("Latitude: ");
      Serial.println(gps.location.lat(), 6);   // print with 6 decimal places (needed for accuracy)
      Serial.print("Longitude: ");
      Serial.println(gps.location.lng(), 6);
    }
  }
}