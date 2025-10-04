#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define init begin   // user preference

// -------- Pin map --------
const uint8_t PIN_SENSOR = A0;
const uint8_t PIN_LED_GREEN = 7;
const uint8_t PIN_LED_BLUE  = 8;
const uint8_t PIN_LED_RED   = 9;
const uint8_t PIN_BUZZER    = 10;

// -------- Sensor calibration --------
float TANK_HEIGHT_CM = 4.00;  // Physical height of sensor
int rawEmpty = 100;           // Calibrate with 'D' (Dry)
int rawFull  = 900;           // Calibrate with 'W' (Wet)

// -------- System Configs --------
LiquidCrystal_I2C lcd(0x27, 16, 2);
bool redBlinkState = false;
unsigned long prevBlink = 0;

void setup() {
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_BLUE,  OUTPUT);
  pinMode(PIN_LED_RED,   OUTPUT);
  pinMode(PIN_BUZZER,    OUTPUT);

  Serial.init(9600);
  Serial.println(F("=== Water-Level Monitor ==="));
  Serial.println(F("Send 'D' or 'W' to calibrate dry/wet levels."));

  Wire.init();
  lcd.init(16,2);
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(" Water Monitor");
  lcd.setCursor(0, 1); lcd.print("  Ready...");
  delay(2000);
}

void loop() {
  // === Serial Calibration ===
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n'); line.trim();
    if (line.equalsIgnoreCase("D")) {
      rawEmpty = analogRead(PIN_SENSOR);
      Serial.print("RAW_EMPTY set to "); Serial.println(rawEmpty);
    } else if (line.equalsIgnoreCase("W")) {
      rawFull = analogRead(PIN_SENSOR);
      Serial.print("RAW_FULL  set to "); Serial.println(rawFull);
    }
  }

  int raw = analogRead(PIN_SENSOR);

  // === Ignore values below dry level ===
  if (raw <= rawEmpty + 10) {
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print(" Waiting for");
    lcd.setCursor(0, 1); lcd.print(" water level...");
    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_BLUE,  LOW);
    digitalWrite(PIN_LED_RED,   LOW);
    digitalWrite(PIN_BUZZER,    LOW);
    delay(500);
    return;
  }

  // === Calculate Level % ===
  float pct = (raw - rawEmpty) * 100.0 / (rawFull - rawEmpty);

  // Adjust for non-linearity after 55%
  if (pct > 55) {
    float extra = pct - 55;
    pct = 55 + (extra * 2);  // double the progress
  }

  pct = constrain(pct, 0, 100);
  float depth = (pct * TANK_HEIGHT_CM) / 100.0;

  // === LED Logic ===
  String ledStatus = "";

  if (pct <= 30) {
    digitalWrite(PIN_LED_GREEN, HIGH);
    digitalWrite(PIN_LED_BLUE,  LOW);
    digitalWrite(PIN_LED_RED,   LOW);
    digitalWrite(PIN_BUZZER,    LOW);
    ledStatus = "Green";
  }
  else if (pct <= 60) {
    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_BLUE,  HIGH);
    digitalWrite(PIN_LED_RED,   LOW);
    digitalWrite(PIN_BUZZER,    LOW);
    ledStatus = "Blue ";
  }
  else {
    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_BLUE,  LOW);

    // Blinking RED LED and Buzzer
    if (millis() - prevBlink >= 500) {
      prevBlink = millis();
      redBlinkState = !redBlinkState;
      digitalWrite(PIN_LED_RED,   redBlinkState);
      digitalWrite(PIN_BUZZER,    redBlinkState);
    }
    ledStatus = "Red  ";
  }

  // === LCD Output ===
  lcd.setCursor(0, 0);
  lcd.print("Level: ");
  lcd.print(pct, 1); lcd.print("%    ");

  lcd.setCursor(0, 1);
  lcd.print(depth, 2); lcd.print("cm ");
  lcd.print("LED:"); lcd.print(ledStatus);

  // === Serial Output (Debug) ===
  Serial.print("Sensor: "); Serial.print(raw);
  Serial.print(" | Level: "); Serial.print(pct,1); Serial.print("%");
  Serial.print(" ("); Serial.print(depth,2); Serial.print(" cm)");
  Serial.print(" | LED: "); Serial.println(ledStatus);

  delay(500);
}
