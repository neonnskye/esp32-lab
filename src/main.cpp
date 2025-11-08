// Blynk config
#define BLYNK_TEMPLATE_ID "TMPL6MMWWSj0s"
#define BLYNK_TEMPLATE_NAME "ESP32 Lab"
#define BLYNK_AUTH_TOKEN "w5SdRS1cFNhZjq85IrGkA1LK_GI8iWk_"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <SPI.h>
#include <MFRC522.h>

// WiFi config
const char *ssid = "Slt2657";
const char *pass = "Amrith@123";

// ESP32 pins
constexpr uint8_t SDA_PIN = 21;
constexpr uint8_t RST_PIN = 22;
MFRC522 mfrc522(SDA_PIN, RST_PIN);

String lastUID = "";

void setup()
{
  Serial.begin(115200);
  delay(100);

  // Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  Serial.println("Blynk connected");

  // MFRC522
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("MFRC522 ready");
}

void loop()
{
  Blynk.run(); // keep Blynk running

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
    Blynk.virtualWrite(V0, uidStr); // or V1, whichever you’re using
    Serial.println("Sent new UID to Blynk");
  }

  mfrc522.PICC_HaltA();
  delay(300); // small pause
}