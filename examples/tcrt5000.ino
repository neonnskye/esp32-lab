#define IR_PIN1 32
#define IR_PIN2 33

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN1, INPUT);
  pinMode(IR_PIN2, INPUT);
}

void loop() {
  int pin1Value = digitalRead(IR_PIN1);
  int pin2Value = digitalRead(IR_PIN2);

  Serial.print("Bottle 1: ");
  if (pin1Value == LOW) {
    Serial.print("Present, ");
  } else {
    Serial.print("Removed, ");
  }

  Serial.print("Bottle 2: ");
  if (pin2Value == LOW) {
    Serial.println("Present");
  } else {
    Serial.println("Removed");
  }

  delay(2000);
}
