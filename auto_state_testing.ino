#include <Wire.h> 
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <Adafruit_GFX.h>

// Create BNO055 object
Adafruit_BNO055 bno = Adafruit_BNO055(55, 0x28);

// State variables
String state = "Parked";  // Initial state
const int Stationary_time = 5000;  // Time to confirm stationary state (ms)
unsigned long startTime = 0;

// Button
const int buttonPin = 11;  // Push button digital pin
bool lastButtonState = HIGH;
int pressCount = 0;

void setup() {
  Serial.begin(9600);
  Serial.println("Setup started...");
  pinMode(buttonPin, INPUT_PULLUP);  // Use internal pull-up
  lastButtonState = digitalRead(buttonPin);
  delay(1000);  // Give time to initialize

  // Initialize BNO055
  if (!bno.begin()) {
    Serial.println("BNO055 not detected.");
    while (1);  // Stop here if not detected
  }

  bno.setExtCrystalUse(true);
  Serial.println("BNO055 initialized.");
}

void loop() {
  handleButton();
  auto_state();
  delay(10);
}

void auto_state() {
  imu::Vector<3> linAccel = bno.getVector(Adafruit_BNO055::VECTOR_LINEARACCEL);
  float linAccX = abs(linAccel.x());

  // If acceleration exceeds threshold, assume cruising
  if (linAccX >= 0.5) {
    state = "Cruising";
    startTime = millis();  // Reset stationary timer
  } 
  else {
    // If no motion for long enough, switch to Stationary
    if ((millis() - startTime) >= Stationary_time) {
      state = "Stationary";
    }

    // Only switch to Parked if already Stationary AND button pressed
    if (state == "Stationary" && (pressCount % 2 == 1)) {
      state = "Parked";
    }
  }

  // Print to Serial Monitor
  Serial.print("State: ");
  Serial.print(state);
  Serial.print("  | LinAccX: ");
  Serial.println(linAccX, 3);
}
void handleButton() {
  bool currentState = digitalRead(buttonPin);   // Read current state (HIGH or LOW)

  if (lastButtonState == HIGH && currentState == LOW) {
    // A transition from not-pressed to pressed → a button press occurred
    pressCount++;  // Count the press or toggle behavior
  }

  lastButtonState = currentState;  // Update for next loop iteration
}