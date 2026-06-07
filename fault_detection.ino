#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== PINS =====
#define LINE_A1 4
#define LINE_B1 23
#define LINE_A2 5
#define LINE_B2 22

#define RELAY 18
#define HOUSE1 16
#define HOUSE2 19

#define POT 35
#define TEMP_PIN 34
#define RESET_BTN 13

// ===== VARIABLES =====
int potValue = 0;
int potMin = 4095;
int potMax = 0;
bool calibrated = false;

float temp = 0;

int lastFault = 0;

// ===== SMOOTH READ =====
int smoothRead(int pin) {
  long sum = 0;
  for(int i=0;i<20;i++){
    sum += analogRead(pin);
    delay(2);
  }
  return sum / 20;
}

void setup() {

  Serial.begin(115200);
  SerialBT.begin("Fault_System");  // Bluetooth name

  Wire.begin(21, 17);

  pinMode(LINE_A1, INPUT_PULLUP);
  pinMode(LINE_A2, INPUT_PULLUP);

  pinMode(LINE_B1, INPUT);
  pinMode(LINE_B2, INPUT);

  pinMode(RESET_BTN, INPUT_PULLUP);

  pinMode(RELAY, OUTPUT);
  pinMode(HOUSE1, OUTPUT);
  pinMode(HOUSE2, OUTPUT);

  analogSetAttenuation(ADC_11db);

  lcd.init();
  lcd.backlight();

  digitalWrite(HOUSE1, HIGH);
  digitalWrite(HOUSE2, HIGH);
  digitalWrite(RELAY, HIGH);

  Serial.println("SYSTEM STARTED");
}

void loop() {

  int A1 = digitalRead(LINE_A1);
  int B1 = digitalRead(LINE_B1);
  int A2 = digitalRead(LINE_A2);
  int B2 = digitalRead(LINE_B2);

  // ===== POT =====
  potValue = smoothRead(POT);

  if (!calibrated) {
    if (potValue < potMin) potMin = potValue;
    if (potValue > potMax) potMax = potValue;
    if ((potMax - potMin) > 500) calibrated = true;
  }

  float potPercent = 0;
  if (potMax > potMin) {
    potPercent = ((potValue - potMin) * 100.0) / (potMax - potMin);
  }

  potPercent = constrain(potPercent, 0, 100);

  // ===== TEMP =====
  int raw = smoothRead(TEMP_PIN);
  float voltage = raw * (3.3 / 4095.0);
  temp = (voltage * 100) + 13;

  // ===== FAULT DETECT =====
  int currentFault = 0;

  if (A1 == 0 && B1 == 0) currentFault = 1;
  else if (A2 == 0 && B2 == 0) currentFault = 6;
  else if (A1 == 1 && B1 == 1) currentFault = 2;
  else if (A2 == 1 && B2 == 1) currentFault = 3;
  else if (potPercent > 70) currentFault = 4;
  else if (temp > 37.0) currentFault = 5;

  if (currentFault != 0) lastFault = currentFault;

  if (digitalRead(RESET_BTN) == LOW) lastFault = 0;

  // ===== BLUETOOTH OUTPUT =====
  SerialBT.print("Fault: ");

  if (lastFault == 0) SerialBT.print("NORMAL");
  else if (lastFault == 1 || lastFault == 6) SerialBT.print("L-G FAULT");
  else if (lastFault == 2 || lastFault == 3) SerialBT.print("L-L FAULT");
  else if (lastFault == 4) SerialBT.print("OVER CURRENT");
  else if (lastFault == 5) SerialBT.print("OVER TEMP");

  SerialBT.print(" | Temp: ");
  SerialBT.print(temp);

  SerialBT.print(" | Tower: ");

  if (lastFault == 1 || lastFault == 2) SerialBT.print("1-2");
  else if (lastFault == 6 || lastFault == 3) SerialBT.print("2-3");
  else SerialBT.print("NONE");

  SerialBT.println();

  // ===== LCD =====
  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("P:");
  lcd.print((int)potPercent);
  lcd.print("% T:");
  lcd.print(temp,1);

  lcd.setCursor(0,1);

  if (lastFault == 0) {
    lcd.print("SYSTEM NORMAL");
    digitalWrite(HOUSE1, HIGH);
    digitalWrite(HOUSE2, HIGH);
    digitalWrite(RELAY, HIGH);
  }

  else if (lastFault == 1) {
    lcd.print("L-G FAULT");
    digitalWrite(HOUSE1, HIGH);
    digitalWrite(HOUSE2, LOW);
    digitalWrite(RELAY, LOW);
  }

  else if (lastFault == 6) {
    lcd.print("L-G FAULT");
    digitalWrite(HOUSE1, LOW);
    digitalWrite(HOUSE2, HIGH);
    digitalWrite(RELAY, LOW);
  }

  else if (lastFault == 2) {
    lcd.print("L-L FAULT");
    digitalWrite(HOUSE1, HIGH);
    digitalWrite(HOUSE2, LOW);
    digitalWrite(RELAY, LOW);
  }

  else if (lastFault == 3) {
    lcd.print("L-L FAULT");
    digitalWrite(HOUSE1, LOW);
    digitalWrite(HOUSE2, HIGH);
    digitalWrite(RELAY, LOW);
  }

  else if (lastFault == 4) {
    lcd.print("OVER CURRENT");
    digitalWrite(HOUSE1, LOW);
    digitalWrite(HOUSE2, LOW);
    digitalWrite(RELAY, LOW);
  }

  else if (lastFault == 5) {
    lcd.print("OVER TEMP");
    digitalWrite(HOUSE1, LOW);
    digitalWrite(HOUSE2, LOW);
    digitalWrite(RELAY, LOW);
  }

  delay(1000);
}
