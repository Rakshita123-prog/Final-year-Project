#include <math.h>

double calculateDistance(double lat1, double lon1,
                         double lat2, double lon2)
{
  double R = 6371000.0;

  double dLat = (lat2 - lat1) * PI / 180.0;
  double dLon = (lon2 - lon1) * PI / 180.0;

  double a =
    sin(dLat / 2) * sin(dLat / 2) +
    cos(lat1 * PI / 180.0) *
    cos(lat2 * PI / 180.0) *
    sin(dLon / 2) * sin(dLon / 2);

  double c = 2 * atan2(sqrt(a), sqrt(1 - a));

  return R * c;
}

void setup()
{
  Serial.begin(115200);

  // Ambulance location
  double ambulanceLat = 13.012774;
  double ambulanceLon = 77.704010;

  // Predefined junction location
  double junctionLat = 13.013500;
  double junctionLon = 77.704500;

  double distance = calculateDistance(
    ambulanceLat,
    ambulanceLon,
    junctionLat,
    junctionLon
  );

  Serial.print("Distance to junction: ");
  Serial.print(distance);
  Serial.println(" meters");
}

void loop()
{
}