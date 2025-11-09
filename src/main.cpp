// Blynk config
#define BLYNK_TEMPLATE_ID "TMPL6MMWWSj0s"
#define BLYNK_TEMPLATE_NAME "ESP32 Lab"
#define BLYNK_AUTH_TOKEN "w5SdRS1cFNhZjq85IrGkA1LK_GI8iWk_"

// FirebaseClient
#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>
#include <BlynkSimpleEsp32.h>
#include <SPI.h>
#include <MFRC522.h>

// WiFi config
const char *ssid = "Slt2657";
const char *pass = "Amrith@123";

// ESP32 pins
constexpr uint8_t LED_PIN = 2;
constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t RST_PIN = 22;
MFRC522 mfrc522(SDA_PIN, RST_PIN);

// FirebaseClient
void asyncCB(AsyncResult &aResult);
void processData(AsyncResult &aResult);

UserAuth user_auth("AIzaSyBeU5FmTkxyF8Qa3K9EiVD53PEDNF9VEVU", "theneonnofficial@gmail.com", "amrith123");

FirebaseApp app;

// Use SSL client for network communication
WiFiClientSecure ssl_client;
// Async client for non-blocking operations
using AsyncClient = AsyncClientClass;
AsyncClient async_client(ssl_client);

RealtimeDatabase Database;

// Optional proxy object for async mode without callback
AsyncResult dbResult;

String lastUID = "";

void setup()
{
  Serial.begin(115200);
  delay(100);

  pinMode(LED_PIN, OUTPUT);

  // Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("WiFi connected");

  // Skip certificate verification
  ssl_client.setInsecure();

  // Set timeout for ESP32 core sdk v3.x.
  // Used new timeout APIs instead
  ssl_client.setTimeout(1000);
  ssl_client.setHandshakeTimeout(5);

  initializeApp(async_client, app, getAuth(user_auth), processData, "authTask");

  app.getApp<RealtimeDatabase>(Database);
  Database.url("https://esp32-lab-4569c-default-rtdb.asia-southeast1.firebasedatabase.app");

  // MFRC522
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("MFRC522 ready");
}

void loop()
{
  Blynk.run(); // keep Blynk running
  app.loop();

  // Handle any completed async DB result
  if (dbResult.available())
  {
    processData(dbResult); // process the stored result
  }

  if (!app.ready())
    return;

  if (!mfrc522.PICC_IsNewCardPresent())
  {
    delay(50);
    return;
  }

  if (!mfrc522.PICC_ReadCardSerial())
  {
    // lastUID = ""; // allow requery after card removal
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

  // Query Firebase anyway
  String path = "/users/" + uidStr;
  Serial.printf("Querying RTDB path: %s\n", path.c_str());
  Database.get(async_client, path.c_str(), dbResult, false);

  mfrc522.PICC_HaltA();
  delay(300); // small pause
}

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
    Firebase.printf("task: %s, payload: %s\n", aResult.uid().c_str(), aResult.c_str());
    String payload = aResult.c_str();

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