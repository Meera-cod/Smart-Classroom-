/*
  CAMPUS ENERGY GUARDIAN
  Complete prototype code - Arduino Uno R3

  MAIN FUNCTIONS
  1. PIR detects movement and keeps the room occupied for a timeout period.
  2. LDR measures ambient light.
  3. Four LEDs turn ON only when the room is occupied AND it is dark.
  4. Fan driver control turns ON while the room is occupied.
  5. Optional Serial Monitor status output.

  WIRING ASSUMPTIONS
  PIR: VCC -> 5V, GND -> GND, OUT -> D2
  LDR module: VCC -> 5V, GND -> GND, AO -> A0
  LED1..LED4: Arduino D3,D4,D5,D6 -> 220 ohm resistor -> LED anode;
              LED cathode -> GND
  FAN: D9 -> compatible driver's PWM/enable input (ONLY if the driver
       specifically supports this arrangement). Fan connects to driver output.
       Use a separate regulated 5V fan supply sized for the fan.
       Connect supply negative, driver GND and Arduino GND together.
  Do not connect a fan directly to an Arduino pin.

  IMPORTANT:
  - Confirm the exact motor-driver model and its pinout before connecting it.
  - If your driver needs IN1/IN2 instead of one PWM/enable pin, this code's
    fan output section must be adapted to that driver's datasheet.
  - LDR analog readings vary by module. Check Serial Monitor and adjust
    DARK_THRESHOLD and DARK_WHEN_READING_BELOW.
  - PIR detects motion, not guaranteed human presence. Test the timeout.
  - This is a low-voltage demonstration model, not for direct 230V AC wiring.
*/

const byte PIR_PIN = 2;

const byte LED_PINS[4] = {3, 4, 5, 6};

// Assumption: D9 is connected to a driver PWM/enable input.
const byte FAN_CONTROL_PIN = 9;

// LDR analog input
const byte LDR_PIN = A0;

// ---------------- USER SETTINGS ----------------

// Time to keep the room considered occupied after the last movement.
// Set to 120000UL for 2 minutes; use 10000UL for a 10-second bench test.
const unsigned long OCCUPANCY_HOLD_MS = 120000UL;

// LDR threshold: analogRead normally returns 0 to 1023.
// Check Serial Monitor in bright and dark conditions, then adjust this.
const int DARK_THRESHOLD = 500;

// Many modules give a lower AO reading in darkness; some may behave opposite.
// Set true if readings are LOWER in darkness.
// Set false if readings are HIGHER in darkness.
const bool DARK_WHEN_READING_BELOW = true;

// Set to 255 for full fan command, or lower for a supported PWM driver.
const byte FAN_SPEED = 255;

// ---------------- INTERNAL VARIABLES ----------------

unsigned long lastMotionTime = 0;
bool occupancyDetected = false;
unsigned long lastStatusPrint = 0;

void setAllLights(bool turnOn) {
  for (byte i = 0; i < 4; i++) {
    digitalWrite(LED_PINS[i], turnOn ? HIGH : LOW);
  }
}

bool isRoomDark(int ldrValue) {
  if (DARK_WHEN_READING_BELOW) {
    return ldrValue < DARK_THRESHOLD;
  } else {
    return ldrValue > DARK_THRESHOLD;
  }
}

void setFan(bool turnOn) {
  // This assumes the driver has a PWM/enable input compatible with D9.
  analogWrite(FAN_CONTROL_PIN, turnOn ? FAN_SPEED : 0);
}

void setup() {
  pinMode(PIR_PIN, INPUT);

  for (byte i = 0; i < 4; i++) {
    pinMode(LED_PINS[i], OUTPUT);
  }

  pinMode(FAN_CONTROL_PIN, OUTPUT);

  setAllLights(false);
  setFan(false);

  Serial.begin(9600);
  Serial.println();
  Serial.println("=== CAMPUS ENERGY GUARDIAN ===");
  Serial.println("PIR sensor stabilising. Please wait about 30 seconds...");

  // Allow PIR sensor to initialise.
  delay(30000);

  Serial.println("System ready.");
  Serial.println("Move in front of the PIR sensor to test.");
}

void loop() {
  unsigned long now = millis();

  // 1. Read PIR motion sensor.
  int pirState = digitalRead(PIR_PIN);

  if (pirState == HIGH) {
    lastMotionTime = now;
    occupancyDetected = true;
  } else if (occupancyDetected &&
             (now - lastMotionTime >= OCCUPANCY_HOLD_MS)) {
    occupancyDetected = false;
  }

  // 2. Read ambient light.
  int ldrValue = analogRead(LDR_PIN);
  bool roomIsDark = isRoomDark(ldrValue);

  // 3. Decide whether classroom lights are required.
  bool lightsShouldBeOn = occupancyDetected && roomIsDark;

  // 4. Control four classroom LEDs.
  setAllLights(lightsShouldBeOn);

  // 5. Control fan while classroom is considered occupied.
  setFan(occupancyDetected);

  // 6. Print status once every second.
  if (now - lastStatusPrint >= 1000UL) {
    lastStatusPrint = now;

    Serial.print("PIR: ");
    Serial.print(pirState == HIGH ? "MOTION" : "NO MOTION");

    Serial.print(" | Occupancy: ");
    Serial.print(occupancyDetected ? "OCCUPIED" : "EMPTY");

    Serial.print(" | LDR: ");
    Serial.print(ldrValue);

    Serial.print(" | Room: ");
    Serial.print(roomIsDark ? "DARK" : "BRIGHT");

    Serial.print(" | Lights: ");
    Serial.print(lightsShouldBeOn ? "ON" : "OFF");

    Serial.print(" | Fan: ");
    Serial.println(occupancyDetected ? "ON" : "OFF");
  }
}