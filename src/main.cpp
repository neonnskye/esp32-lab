// Blynk config
#define BLYNK_TEMPLATE_ID "TMPL6MMWWSj0s"
#define BLYNK_TEMPLATE_NAME "ESP32 Lab"
#define BLYNK_AUTH_TOKEN "w5SdRS1cFNhZjq85IrGkA1LK_GI8iWk_"

// FirebaseClient
#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Adafruit_BMP280.h>
#include <DHT.h>

// ESP32 pins
constexpr uint8_t LED_PIN = 2;
constexpr uint8_t BMP_CS_PIN = 10;
constexpr uint8_t BMP_MOSI_PIN = 11;
constexpr uint8_t BMP_MISO_PIN = 12;
constexpr uint8_t BMP_SCK_PIN = 13;
constexpr uint8_t BMP_SDA_PIN = 16;
constexpr uint8_t BMP_SCL_PIN = 17;
constexpr uint8_t MFRC522_SDA_PIN = 21;
constexpr uint8_t MFRC522_RST_PIN = 22;
constexpr uint8_t DHT22_DAT_PIN = 26;
constexpr uint8_t IR_PIN_1 = 32;
constexpr uint8_t IR_PIN_2 = 33;

MFRC522 mfrc522(MFRC522_SDA_PIN, MFRC522_RST_PIN);
DHT dht(DHT22_DAT_PIN, DHT22);

// FirebaseClient
void asyncCB(AsyncResult &aResult);
void processData(AsyncResult &aResult);

UserAuth user_auth("AIzaSyBeU5FmTkxyF8Qa3K9EiVD53PEDNF9VEVU", "theneonnofficial@gmail.com", "amrith123");

FirebaseApp app;
WiFiClientSecure ssl_client;
using AsyncClient = AsyncClientClass;
AsyncClient async_client(ssl_client);

RealtimeDatabase Database;
AsyncResult dbResult;

Adafruit_BMP280 bmp;
boolean bmpAvailable = false;

String lastUID = "";

// Polling config
unsigned long lastWriteMillis = 0;
const unsigned long WRITE_INTERVAL = 60000;
unsigned long lastSensorMillis = 0;
const unsigned long SENSOR_INTERVAL = 2000;

bool firstSensorRead = true;
bool firstBlynkWrite = true;

// Sensor variables
float bmpTemp = NAN;
float bmpPressure = NAN;
float temp = NAN;
float humidity = NAN;
int pin1Value = HIGH, pin2Value = HIGH;
bool bottle1Present = false;
bool bottle2Present = false;

void setup()
{
  Serial.begin(115200);
  delay(100);

  pinMode(LED_PIN, OUTPUT);
  pinMode(IR_PIN_1, INPUT);
  pinMode(IR_PIN_2, INPUT);

  // WiFiManager
  // TODO: If Wi-Fi drops after first connect, we're fucked
  WiFiManager wm;
  // wm.resetSettings(); // uncomment for debugging
  bool res = wm.autoConnect("Prometheus NodeMCU-32S");

  if (!res)
  {
    Serial.println("Failed to connect (portal closed) — restarting...");
    delay(3000);
    ESP.restart();
  }

  Serial.print("Connected to WiFi. IP: ");
  Serial.println(WiFi.localIP());

  // Now initialize Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, WiFi.SSID().c_str(), WiFi.psk().c_str());

  // Initialize Firebase
  ssl_client.setInsecure(); // skips certificate verification FIXME: this is bad
  ssl_client.setTimeout(1000);
  ssl_client.setHandshakeTimeout(5);

  initializeApp(async_client, app, getAuth(user_auth), processData, "authTask");

  app.getApp<RealtimeDatabase>(Database);
  Database.url("https://esp32-lab-4569c-default-rtdb.asia-southeast1.firebasedatabase.app");

  // MFRC522
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("MFRC522 ready"); // FIXME: what if MFRC522 not found

  // BMP280
  Wire.begin(BMP_SDA_PIN, BMP_SCL_PIN);
  unsigned status;
  status = bmp.begin(0x76);
  if (!status)
  {
    Serial.println("BMP280 not found");
    bmpAvailable = false;
  }
  else
  {
    Serial.println("BMP280 ready");
    bmpAvailable = true;
  }

  /* Default settings from datasheet. */
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,     /* Operating Mode. */
                  Adafruit_BMP280::SAMPLING_X2,     /* Temp. oversampling */
                  Adafruit_BMP280::SAMPLING_X16,    /* Pressure oversampling */
                  Adafruit_BMP280::FILTER_X16,      /* Filtering. */
                  Adafruit_BMP280::STANDBY_MS_500); /* Standby time. */

  dht.begin(); // FIXME: what if DHT22 not found
  delay(2000);
  Serial.println("DHT22 ready");
}

void loop()
{
  Blynk.run(); // keep Blynk running
  app.loop();

  // Handle any completed async DB result
  if (dbResult.available())
  {
    processData(dbResult);
  }

  if (!app.ready())
    return;

  // Periodic sensor reads
  if (firstSensorRead || millis() - lastSensorMillis >= SENSOR_INTERVAL)
  {
    firstSensorRead = false;
    lastSensorMillis = millis();

    // BMP280
    if (bmpAvailable) // FIXME: invert this logic
    {
      bmpTemp = bmp.readTemperature();  // °C
      bmpPressure = bmp.readPressure(); // Pa

      Serial.print(F("Temperature = "));
      Serial.print(bmpTemp);
      Serial.println(" *C");

      Serial.print(F("Pressure = "));
      Serial.print(bmpPressure);
      Serial.println(" Pa");

      Serial.println();
    }
    else
    {
      bmpTemp = NAN;
      bmpPressure = NAN;
    }

    // DHT 22
    temp = dht.readTemperature();
    humidity = dht.readHumidity();

    Serial.print("Temp: ");
    Serial.print(temp);
    Serial.print(" C ");
    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" % ");
    Serial.println();

    // TCRT5000
    int newPin1Value = digitalRead(IR_PIN_1);
    int newPin2Value = digitalRead(IR_PIN_2);

    bool newBottle1Present = (newPin1Value == LOW); // LOW == Present
    bool newBottle2Present = (newPin2Value == LOW);

    // Bottle 1: send immediately if state changed
    if (newBottle1Present != bottle1Present)
    {
      bottle1Present = newBottle1Present;
      Blynk.virtualWrite(V5, bottle1Present ? 1 : 0); // instant send on change
      Serial.printf("Blynk: V5=%d\n", bottle1Present ? 1 : 0);
      Serial.print("Bottle 1 changed -> ");
      Serial.println(bottle1Present ? "Present" : "Removed");
    }
    else
    {
      Serial.print("Bottle 1: ");
      Serial.print(bottle1Present ? "Present, " : "Removed, ");
    }

    // Bottle 2: send immediately if state changed
    if (newBottle2Present != bottle2Present)
    {
      bottle2Present = newBottle2Present;
      Blynk.virtualWrite(V6, bottle2Present ? 1 : 0); // instant send on change
      Serial.printf("Blynk: V6=%d\n", bottle2Present ? 1 : 0);
      Serial.print("Bottle 2 changed -> ");
      Serial.println(bottle2Present ? "Present" : "Removed");
    }
    else
    {
      Serial.print("Bottle 2: ");
      Serial.println(bottle2Present ? "Present" : "Removed");
    }

    Serial.println();
  }

  // Periodic Blynk writes
  if (firstBlynkWrite || millis() - lastWriteMillis >= WRITE_INTERVAL)
  {
    firstBlynkWrite = false;
    lastWriteMillis = millis();

    // Only send BMP values if the sensor is available and values are finite
    // TODO: Send multiple values at once?
    if (bmpAvailable && isfinite(bmpTemp) && isfinite(bmpPressure))
    {
      Blynk.virtualWrite(V1, bmpTemp);             // °C
      float bmpPressure_hPa = bmpPressure / 100.0; // Pa -> hPa
      Serial.printf("Blynk: V1=%.2f C\n", bmpTemp);
      Blynk.virtualWrite(V2, bmpPressure_hPa); // hPa
      Serial.printf("Blynk: V2=%.2f hPa\n", bmpPressure_hPa);
    }
    else
    {
      Serial.println("BMP280 unavailable or invalid reading — not sending to Blynk");
    }

    // DHT readings: check for validity before sending
    if (isfinite(temp))
    {
      Blynk.virtualWrite(V3, temp);
      Serial.printf("Blynk: V3=%.2f C\n", temp);
    }
    else
    {
      Serial.println("DHT temp invalid");
    }

    if (isfinite(humidity))
    {
      Blynk.virtualWrite(V4, humidity);
      Serial.printf("Blynk: V4=%.2f %%\n", humidity);
    }
    else
    {
      Serial.println("DHT humidity invalid");
    }
  }

  if (!mfrc522.PICC_IsNewCardPresent())
  {
    delay(50);
    return;
  }

  if (!mfrc522.PICC_ReadCardSerial())
  {
    delay(50);
    return;
  }

  // build hex UID string
  String uidStr = "";
  for (byte i = 0; i < mfrc522.uid.size; i++)
  {
    if (mfrc522.uid.uidByte[i] < 0x10)
      uidStr += "0";
    uidStr += String(mfrc522.uid.uidByte[i], HEX);
  }
  uidStr.toUpperCase();

  Serial.print("Read UID: ");
  Serial.println(uidStr);

  // send only if a new UID is detected
  if (uidStr != lastUID)
  {
    lastUID = uidStr;
    Blynk.virtualWrite(V0, uidStr);
    Serial.println("Sent new UID to Blynk");
  }

  // Query Firebase for all UIDs
  String path = "/users/" + uidStr;
  Serial.printf("Querying RTDB path: %s\n", path.c_str());
  Database.get(async_client, path.c_str(), dbResult, false);

  mfrc522.PICC_HaltA();
  delay(300);
}

// These logs are too verbose
void processData(AsyncResult &aResult)
{
  // Exits when no result is available when calling from the loop.
  if (!aResult.isResult())
    return;

  if (aResult.isEvent())
    Firebase.printf("Event task: %s, msg: %s, code: %d\n", aResult.uid().c_str(), aResult.eventLog().message().c_str(), aResult.eventLog().code());

  if (aResult.isDebug())
    Firebase.printf("Debug task: %s, msg: %s\n", aResult.uid().c_str(), aResult.debug().c_str());

  if (aResult.isError())
    Firebase.printf("Error task: %s, msg: %s, code: %d\n", aResult.uid().c_str(), aResult.error().message().c_str(), aResult.error().code());

  if (aResult.available())
  {
    String payload = aResult.c_str();
    Firebase.printf("task: %s, payload: %s\n", aResult.uid().c_str(), payload.c_str());

    // Check for missing user
    if (payload == "null")
    {
      Serial.println("User not found in RTDB!");
      return;
    }

    // Parse for isAuthorized = true
    if (payload.indexOf("\"isAuthorized\":true") != -1)
    {
      Serial.println("Access granted ✅");

      // 🔆 Pure aesthetic
      for (int i = 0; i < 2; i++)
      {
        digitalWrite(LED_PIN, HIGH);
        delay(200);
        digitalWrite(LED_PIN, LOW);
        delay(150);
      }
    }
    else
    {
      Serial.println("Access denied ❌");
      digitalWrite(LED_PIN, LOW); // Ensure LED is OFF
    }
  }
}