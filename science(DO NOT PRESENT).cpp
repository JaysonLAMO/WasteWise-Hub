#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// ---------- LCD ----------
LiquidCrystal_I2C lcd(0x27, 16, 2);   // change to 0x3F if your LCD does not show text

// ---------- Pins ----------
const int trigPin = 7;
const int echoPin = 6;

const int metalSensorPin = 3;     // LJ12A3-4-Z/BX signal pin
const int moisturePin = A0;       // Soil moisture sensor analog pin
const int servoPin = 9;           // Servo for sorting flap

const int redLed = 8;
const int greenLed = 10;
const int blueLed = 11;

// ---------- Settings ----------
const int moistureThreshold = 500;     // adjust after testing
const int trashDetectDistance = 12;    // cm

Servo sorterServo;

// ---------- Functions ----------
long readDistanceCM() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // 30 ms timeout
  if (duration == 0) return 999;

  long distance = duration * 0.034 / 2;
  return distance;
}

void turnOffLeds() {
  digitalWrite(redLed, LOW);
  digitalWrite(greenLed, LOW);
  digitalWrite(blueLed, LOW);
}

void showReady() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SMART WASTE SYS");
  lcd.setCursor(0, 1);
  lcd.print("READY...");
}

void showResult(String type) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("TRASH TYPE:");

  lcd.setCursor(0, 1);

  if (type == "METAL") {
    lcd.print("METAL WASTE");
    turnOffLeds();
    digitalWrite(redLed, HIGH);
  }
  else if (type == "ORGANIC") {
    lcd.print("ORGANIC WASTE");
    turnOffLeds();
    digitalWrite(greenLed, HIGH);
  }
  else {
    lcd.print("GENERAL/MIXED");
    turnOffLeds();
    digitalWrite(blueLed, HIGH);
  }
}

void moveServoForType(String type) {
  // Adjust these angles to match your physical flap
  if (type == "METAL") {
    sorterServo.write(30);
  }
  else if (type == "ORGANIC") {
    sorterServo.write(90);
  }
  else {
    sorterServo.write(150);
  }

  delay(1200);
  sorterServo.write(90);   // return to center
}

// ---------- Setup ----------
void setup() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(metalSensorPin, INPUT_PULLUP); // common for NPN sensor output
  pinMode(moisturePin, INPUT);

  pinMode(redLed, OUTPUT);
  pinMode(greenLed, OUTPUT);
  pinMode(blueLed, OUTPUT);

  sorterServo.attach(servoPin);
  sorterServo.write(90);

  lcd.init();
  lcd.backlight();

  Serial.begin(9600);

  showReady();
}

// ---------- Main Loop ----------
void loop() {
  long distance = readDistanceCM();

  // Detect trash near entry
  if (distance <= trashDetectDistance) {
    delay(300); // small confirmation delay

    int metalState = digitalRead(metalSensorPin);
    int moistureValue = analogRead(moisturePin);

    Serial.print("Distance: ");
    Serial.print(distance);
    Serial.print(" cm | MetalState: ");
    Serial.print(metalState);
    Serial.print(" | Moisture: ");
    Serial.println(moistureValue);

    String trashType = "GENERAL/MIXED";

    // LJ12A3 sensors often go LOW when metal is detected
    if (metalState == LOW) {
      trashType = "METAL";
    }
    else if (moistureValue > moistureThreshold) {
      trashType = "ORGANIC";
    }

    showResult(trashType);
    moveServoForType(trashType);

    delay(1500);
    showReady();

    // Wait until trash leaves the detection zone
    while (readDistanceCM() <= trashDetectDistance) {
      delay(100);
    }
  }
}