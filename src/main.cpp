#include <Arduino.h>

// Pin definitions for 74HC595 (Relays)
#define RELAY_DATA 12
#define RELAY_CLOCK 22
#define RELAY_LATCH 23
#define RELAY_OE 13

// Pin definitions for 74HC165 (Digital Inputs)
#define INPUT_DATA 15
#define INPUT_CLOCK 2
#define INPUT_LOAD 0

// Analog Inputs
const int AI_PINS[] = {34, 39, 35, 36};
// DAC Outputs (not used in this test, but defined)
const int DAC_PINS[] = {25, 26};


byte relayState = 0;
int step = 0;
unsigned long lastAction = 0;
int relayIndex = 0; // for stepwise relay control

void updateRelays(byte mask) {
  digitalWrite(RELAY_OE, LOW); // Enable outputs (active low)
  digitalWrite(RELAY_LATCH, LOW);
  shiftOut(RELAY_DATA, RELAY_CLOCK, MSBFIRST, mask);
  digitalWrite(RELAY_LATCH, HIGH);
  relayState = mask;
}

byte readInputs() {
  digitalWrite(INPUT_LOAD, LOW);
  delayMicroseconds(5);
  digitalWrite(INPUT_LOAD, HIGH);
  byte inputs = shiftIn(INPUT_DATA, INPUT_CLOCK, MSBFIRST);
  return inputs;
}

void printStatus() {
  byte inputs = readInputs();
  Serial.print("Inputs: ");
  Serial.print(inputs, BIN);
  Serial.print(" | AI34: ");
  Serial.println(analogRead(AI_PINS[0]));
}

void setup() {
  // Hardware initialization first
  pinMode(RELAY_DATA, OUTPUT);
  pinMode(RELAY_CLOCK, OUTPUT);
  pinMode(RELAY_LATCH, OUTPUT);
  pinMode(RELAY_OE, OUTPUT);
  digitalWrite(RELAY_OE, LOW); // Enable outputs
  updateRelays(0); // All off
  pinMode(INPUT_DATA, INPUT);
  pinMode(INPUT_CLOCK, OUTPUT);
  pinMode(INPUT_LOAD, OUTPUT);
  digitalWrite(INPUT_LOAD, HIGH);
  for (int i = 0; i < 4; i++) pinMode(AI_PINS[i], INPUT);
  for (int i = 0; i < 2; i++) pinMode(DAC_PINS[i], OUTPUT);
  delay(500); // Let USB CDC settle before Serial
  Serial.begin(115200);
  while (!Serial) { ; }
  delay(100); // Short delay for stability
  Serial.println("ES32D26 Hardware Test Start");
  lastAction = millis() + 2000;
}

void loop() {
  if (step > 5) {
    // Halt program after test completion
    Serial.println("Program halted. All relays OFF.");
    while (true) {
      delay(1000);
    }
  }
  if (millis() - lastAction < 2000) return;
  lastAction = millis();
  switch (step) {
    case 0:
      printStatus();
      Serial.print("Step 0: Turning on relays one by one. Index: ");
      Serial.println(relayIndex);
      relayState |= (1 << relayIndex);
      updateRelays(relayState);
      relayIndex++;
      if (relayIndex >= 8) {
        step++;
        relayIndex = 7;
      }
      break;
    case 1:
      printStatus();
      Serial.print("Step 1: Turning off relays one by one. Index: ");
      Serial.println(relayIndex);
      relayState &= ~(1 << relayIndex);
      updateRelays(relayState);
      relayIndex--;
      if (relayIndex < 0) {
        step++;
      }
      break;
    case 2:
      printStatus();
      Serial.println("Step 2: Turning all relays ON");
      relayState = 0xFF;
      updateRelays(relayState);
      step++;
      break;
    case 3:
      printStatus();
      Serial.println("Step 3: Turning all relays OFF");
      relayState = 0x00;
      updateRelays(relayState);
      step++;
      break;
    case 4:
      printStatus();
      Serial.println("Step 4: Test complete. All relays OFF. Program will stop.");
      relayState = 0x00;
      updateRelays(relayState);
      step++;
      break;
  }
}