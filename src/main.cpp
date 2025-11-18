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
#include <HX711.h>
#include <ArduinoJson.h>

// ESP32 pins
constexpr uint8_t LED_PIN = 2;
constexpr uint8_t HX711_SCK_PIN = 4;
constexpr uint8_t HX711_DT_PIN = 5;
constexpr uint8_t BUZZER_PIN = 15;
constexpr uint8_t BMP_SDA_PIN = 16;
constexpr uint8_t BMP_SCL_PIN = 17;
constexpr uint8_t MFRC522_SDA_PIN = 21;
constexpr uint8_t MFRC522_RST_PIN = 22;
constexpr uint8_t DHT22_DAT_PIN = 26;
constexpr uint8_t IR_PIN_1 = 32;
constexpr uint8_t IR_PIN_2 = 33;
constexpr uint8_t IR_PIN_3 = 25;
constexpr uint8_t SOL_PIN = 27;

MFRC522 mfrc522(MFRC522_SDA_PIN, MFRC522_RST_PIN);
DHT dht(DHT22_DAT_PIN, DHT22);
HX711 scale;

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

enum RFIDState
{
  RFID_STANDBY,
  RFID_NOT_FOUND,
  RFID_GRANTED,
  RFID_DENIED
};

RFIDState rfidState = RFID_STANDBY;
unsigned long rfidStateMillis = 0;
const unsigned long RFID_STATE_DURATION = 3000; // duration of dashboard state changes + lock/unlock states

// Sensor variables
float bmp280Temp = NAN;
float bmp280Pressure = NAN;
float dht22temp = NAN;
float dht22humidity = NAN;
bool bottle1Present = false;
bool bottle2Present = false;
bool bottle3Present = false;
float hx711Level = NAN;

float lastSentWeight = NAN; // last sent weight

// Bottle config (demo)
const int BOTTLE_MIN_WEIGHT = 215; // grams
const int BOTTLE_MAX_WEIGHT = 540;

// Blynk pins
const int V_UID = V0;
const int V_BMP280_Temp = V1;
const int V_BMP280_Pressure = V2;
const int V_DHT22_Temp = V3;
const int V_DHT22_Humidity = V4;
const int V_Bottle1Present = V5;
const int V_Bottle2Present = V6;
const int V_MFRC522_Color = V7;
const int V_MFRC522_Status = V8;
const int V_Bottle3Present = V9;
const int V_MFRC522_User = V10;
const int V_HX711_Level = V11;

void setup()
{
  Serial.begin(115200);
  delay(100);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(IR_PIN_1, INPUT);
  pinMode(IR_PIN_2, INPUT);
  pinMode(IR_PIN_3, INPUT);
  pinMode(SOL_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW); // ensure buzzer is off
  digitalWrite(SOL_PIN, HIGH);   // start locked (high = locked)

  // WiFiManager
  // FIXME: If Wi-Fi drops after first connect, we're fucked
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
  Blynk.virtualWrite(V_MFRC522_Color, 1);                 // LED must be turned on to change color
  Blynk.setProperty(V_MFRC522_Status, "label", "Status"); // fixing TODO: clean this up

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
  Serial.println("MFRC522 ready");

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

  // DHT22
  dht.begin();
  delay(2000);
  Serial.println("DHT22 ready");

  // HX711
  scale.begin(HX711_DT_PIN, HX711_SCK_PIN);
  scale.set_scale(-519.3); // calculated calibration value
  scale.tare(20);          // FIXME: assumes empty scale on startup
}

void loop()
{
  Blynk.run(); // keep Blynk running
  app.loop();

  if (!app.ready())
    return;

  // Handle any completed async DB result
  if (dbResult.available())
  {
    processData(dbResult);
  }

  if (rfidState != RFID_STANDBY && millis() - rfidStateMillis >= RFID_STATE_DURATION)
  {
    switch (rfidState) // what to do after 3 seconds (before handled in processData)
    {
    case RFID_GRANTED:
      digitalWrite(SOL_PIN, HIGH); // re-lock
      break;
    case RFID_DENIED:
    case RFID_NOT_FOUND:
      digitalWrite(BUZZER_PIN, LOW); // silence buzzer
      break;
    default:
      break;
    }

    Blynk.setProperty(V_MFRC522_Color, "color", "#2BC6FA");
    Blynk.virtualWrite(V_MFRC522_Status, "Standby");
    Blynk.virtualWrite(V_MFRC522_User, "-");
    rfidState = RFID_STANDBY;
  }

  // Periodic sensor reads
  if (firstSensorRead || millis() - lastSensorMillis >= SENSOR_INTERVAL)
  {
    firstSensorRead = false;
    lastSensorMillis = millis();

    // BMP280
    if (bmpAvailable) // FIXME: invert this logic
    {
      bmp280Temp = bmp.readTemperature();  // °C
      bmp280Pressure = bmp.readPressure(); // Pa

      Serial.print(F("Temperature = "));
      Serial.print(bmp280Temp);
      Serial.println(" *C");

      Serial.print(F("Pressure = "));
      Serial.print(bmp280Pressure);
      Serial.println(" Pa");

      Serial.println();
    }
    else
    {
      bmp280Temp = NAN;
      bmp280Pressure = NAN;
    }

    // DHT22
    dht22temp = dht.readTemperature();
    dht22humidity = dht.readHumidity();

    Serial.print("Temp: ");
    Serial.print(dht22temp);
    Serial.print(" C ");
    Serial.print("Humidity: ");
    Serial.print(dht22humidity);
    Serial.println(" % ");
    Serial.println();

    // HX711
    long raw = scale.read_average(10);
    float weight = scale.get_units(10);
    float levelPercent = ((weight - BOTTLE_MIN_WEIGHT) / (BOTTLE_MAX_WEIGHT - BOTTLE_MIN_WEIGHT)) * 100.0;
    hx711Level = constrain(round(levelPercent), 0.0, 100.0);

    Serial.print(F("Raw: "));
    Serial.print(raw);
    Serial.print(F("    Weight: "));
    Serial.print(weight, 2);
    Serial.print(F(" g"));
    Serial.print(F("    Level: "));
    Serial.print(hx711Level, 2);
    Serial.println(F(" %"));
    Serial.println();

    // Send weight to Blynk immediately if change >= 1 gram AND bottle 3 is present
    if (bottle3Present && isfinite(weight) && isfinite(hx711Level))
    {
      if (!isfinite(lastSentWeight) || fabs(weight - lastSentWeight) >= 1.0)
      {
        lastSentWeight = weight;
        Blynk.virtualWrite(V_HX711_Level, hx711Level);
        Serial.printf("Blynk: V%d=%.2f %% (weight change detected: %.2f g)\n", V_HX711_Level, hx711Level, weight);
      }
    }
    else if (!bottle3Present)
    {
      // Reset last sent weight when bottle is removed
      lastSentWeight = NAN;
    }

    // TCRT5000
    int newIR1Value = digitalRead(IR_PIN_1);
    int newIR2Value = digitalRead(IR_PIN_2);
    int newIR3Value = digitalRead(IR_PIN_3);

    bool newBottle1Present = (newIR1Value == LOW); // LOW == Present
    bool newBottle2Present = (newIR2Value == LOW);
    bool newBottle3Present = (newIR3Value == LOW);

    // Bottle 1: send immediately if state changed
    if (newBottle1Present != bottle1Present)
    {
      bottle1Present = newBottle1Present;
      Blynk.virtualWrite(V_Bottle1Present, bottle1Present ? 1 : 0); // instant send on change
      Serial.printf("Blynk: V%d=%d\n", V_Bottle1Present, bottle1Present ? 1 : 0);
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
      Blynk.virtualWrite(V_Bottle2Present, bottle2Present ? 1 : 0); // instant send on change
      Serial.printf("Blynk: V%d=%d\n", V_Bottle2Present, bottle2Present ? 1 : 0);
      Serial.print("Bottle 2 changed -> ");
      Serial.println(bottle2Present ? "Present" : "Removed");
    }
    else
    {
      Serial.print("Bottle 2: ");
      Serial.print(bottle2Present ? "Present" : "Removed ");
    }

    // Bottle 3: send immediately if state changed
    if (newBottle3Present != bottle3Present)
    {
      bottle3Present = newBottle3Present;
      Blynk.virtualWrite(V_Bottle3Present, bottle3Present ? 1 : 0); // instant send on change
      Serial.printf("Blynk: V%d=%d\n", V_Bottle3Present, bottle3Present ? 1 : 0);
      Serial.print("Bottle 3 changed -> ");
      Serial.println(bottle3Present ? "Present" : "Removed");
    }
    else
    {
      Serial.print("Bottle 3: ");
      Serial.println(bottle3Present ? "Present" : "Removed");
    }

    Serial.println();
  }

  // Periodic Blynk writes
  if (firstBlynkWrite || millis() - lastWriteMillis >= WRITE_INTERVAL)
  {
    if (firstBlynkWrite)
    {
      // Set LED color and status
      Blynk.setProperty(V_MFRC522_Color, "color", "#2BC6FA");
      Blynk.virtualWrite(V_MFRC522_Status, "Standby"); // does not reflect actual MFRC22 status
      Blynk.virtualWrite(V_MFRC522_User, "-");

      // Send initial weight reading
      if (isfinite(hx711Level))
      {
        Blynk.virtualWrite(V_HX711_Level, hx711Level);
        Serial.printf("Blynk: V%d=%.2f %% (initial)\n", V_HX711_Level, hx711Level);
      }

      if (dht22temp >= 25)
      {
        Blynk.logEvent("high_temperature_warning");
        Serial.println("High temperature warning event logged");
      }

      if (dht22humidity >= 60)
      {
        Blynk.logEvent("high_humidity_warning");
        Serial.println("High humidity warning event logged");
      }
    }

    firstBlynkWrite = false;
    lastWriteMillis = millis();

    // Only send BMP values if the sensor is available and values are finite
    if (bmpAvailable && isfinite(bmp280Temp) && isfinite(bmp280Pressure))
    {
      Blynk.virtualWrite(V_BMP280_Temp, bmp280Temp);  // °C
      float bmpPressure_hPa = bmp280Pressure / 100.0; // Pa -> hPa
      Serial.printf("Blynk: V%d=%.2f C\n", V_BMP280_Temp, bmp280Temp);
      Blynk.virtualWrite(V_BMP280_Pressure, bmpPressure_hPa); // hPa
      Serial.printf("Blynk: V%d=%.2f hPa\n", V_BMP280_Pressure, bmpPressure_hPa);
    }
    else
    {
      Serial.println("BMP280 unavailable or invalid reading — not sending to Blynk");
    }

    // DHT readings: check for validity before sending
    if (isfinite(dht22temp))
    {
      Blynk.virtualWrite(V_DHT22_Temp, dht22temp);
      Serial.printf("Blynk: V%d=%.2f C\n", V_DHT22_Temp, dht22temp);
    }
    else
    {
      Serial.println("DHT temp invalid");
    }

    if (isfinite(dht22humidity))
    {
      Blynk.virtualWrite(V_DHT22_Humidity, dht22humidity);
      Serial.printf("Blynk: V%d=%.2f %%\n", V_DHT22_Humidity, dht22humidity);
    }
    else
    {
      Serial.println("DHT humidity invalid");
    }

    // FIXME: notifications trigger every 1 minute (configure in Blynk)
    if (dht22temp >= 25)
    {
      Blynk.logEvent("high_temperature_warning");
      Serial.println("High temperature warning event logged");
    }

    if (dht22humidity >= 60)
    {
      Blynk.logEvent("high_humidity_warning");
      Serial.println("High humidity warning event logged");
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
    Blynk.virtualWrite(V_UID, uidStr);
    Serial.println("Sent new UID to Blynk");
  }

  // Query Firebase for all UIDs
  String path = "/users/" + uidStr;
  Serial.printf("Querying RTDB path: %s\n", path.c_str());
  Database.get(async_client, path.c_str(), dbResult, false);

  mfrc522.PICC_HaltA();
  delay(300);
}

// TODO: These logs are too verbose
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

      // Sound buzzer
      digitalWrite(BUZZER_PIN, HIGH);
      Blynk.setProperty(V_MFRC522_Color, "color", "#F4A620");
      Blynk.virtualWrite(V_MFRC522_Status, "Not found");

      rfidState = RFID_NOT_FOUND;
      rfidStateMillis = millis();
      return;
    }

    // Parse JSON using ArduinoJson
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);

    if (error)
    {
      Serial.print("JSON deserialization failed: ");
      Serial.println(error.c_str());
      return;
    }

    // Extract user name
    String userName = doc["name"] | "-";

    // Check authorization
    bool isAuthorized = doc["isAuthorized"] | false;

    if (isAuthorized)
    {
      Serial.println("Access granted ✅");
      Serial.print("User: ");
      Serial.println(userName);

      // 🔆 Pure aesthetic
      for (int i = 0; i < 2; i++)
      {
        // Blink LED
        digitalWrite(LED_PIN, HIGH);
        digitalWrite(BUZZER_PIN, HIGH);
        delay(200);
        digitalWrite(LED_PIN, LOW);
        digitalWrite(BUZZER_PIN, LOW);
        delay(150);
      }

      digitalWrite(SOL_PIN, LOW); // unlock
      Blynk.setProperty(V_MFRC522_Color, "color", "#24C48E");
      Blynk.virtualWrite(V_MFRC522_Status, "Granted");
      Blynk.virtualWrite(V_MFRC522_User, userName);

      rfidState = RFID_GRANTED;
      rfidStateMillis = millis();
    }
    else
    {
      Serial.println("Access denied ❌");
      Serial.print("User: ");
      Serial.println(userName);
      digitalWrite(LED_PIN, LOW); // Ensure LED is OFF

      // Sound buzzer
      digitalWrite(BUZZER_PIN, HIGH);
      Blynk.setProperty(V_MFRC522_Color, "color", "#E8202B");
      Blynk.virtualWrite(V_MFRC522_Status, "Denied");
      Blynk.virtualWrite(V_MFRC522_User, userName);

      rfidState = RFID_DENIED;
      rfidStateMillis = millis();
    }
  }
}