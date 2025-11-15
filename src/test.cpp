// Blynk config
#define BLYNK_TEMPLATE_ID "TMPL6MMWWSj0s"
#define BLYNK_TEMPLATE_NAME "ESP32 Lab"
#define BLYNK_AUTH_TOKEN "w5SdRS1cFNhZjq85IrGkA1LK_GI8iWk_"

#include <Arduino.h>
#include <BlynkSimpleEsp32.h>
#include <WiFiManager.h>

// Blynk pins
const int V_MFRC522_Color = V7;
const int V_MFRC522_Status = V8;

// Arrays for colors and labels
const char *colors[3] = {
    "#2BC6FA", // standby
    "#10B981", // access granted
    "#F87171"  // access denied
};

const char *labels[3] = {
    "Standby",
    "Access Granted",
    "Access Denied"};

constexpr uint8_t LED_PIN = 2;

void setup()
{
    Serial.begin(115200);
    delay(100);

    pinMode(LED_PIN, OUTPUT);

    // WiFiManager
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
    Blynk.virtualWrite(V_MFRC522_Color, 1);                 // TODO: Turn LED on before changing color
    Blynk.setProperty(V_MFRC522_Status, "label", "Status"); // fixing
}

void loop()
{
    Blynk.run(); // keep Blynk running

    for (int i = 0; i < 3; i++)
    {
        // Update Blynk
        Blynk.setProperty(V_MFRC522_Color, "color", colors[i]);
        Blynk.virtualWrite(V_MFRC522_Status, labels[i]); // TODO: This should be a virtualwrite

        Serial.printf("Blynk: V_MFRC522_Color = %s\n", colors[i]);
        Serial.printf("Blynk: V_MFRC522_Status = %s\n", labels[i]);

        // LED notification
        digitalWrite(LED_PIN, HIGH);
        delay(1000);
        digitalWrite(LED_PIN, LOW);

        delay(5000); // delay between cycles
    }
}