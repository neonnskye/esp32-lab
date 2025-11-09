#include <DHT.h>

#define DAT_PIN 26

DHT dht(DAT_PIN, DHT22);

void setup() {
  dht.begin();
  delay(2000);
  Serial.begin(115200);
}

void loop() {
  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();
  Serial.print("Temp: ");
  Serial.print(temp);
  Serial.print(" C ");
  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" % ");
  delay(2000);
}
