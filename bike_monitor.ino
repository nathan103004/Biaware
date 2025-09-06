// Required Libraries
#include <Wire.h> 
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// BNO055 setup
Adafruit_BNO055 bno = Adafruit_BNO055(55, 0x28);

// Battery
const int batteryPin = A0;
const int buzzerPin = 3;

// Ultrasonic sensor pins
const int trigPins[3] = {9, 7, 5};
const int echoPins[3] = {10, 8, 6};
float distances[3];
String US_position[3] = {"Left", "Centre", "Right"};

// State management
String state = "Parked";
const int Stationary_time = 5000;
unsigned long startTime = 0;
bool Crash_state = HIGH;
const int crash_button_time = 60000 * 3; // 3 minutes

// Button input
const int buttonPin = 11;
bool lastButtonState = LOW;
bool parkedRequested = false;
bool buttonpressed = false;

// Crash display variables
bool crashOngoing = false;
unsigned long crashStartTime = 0;
bool lastCrashButtonState = LOW;
unsigned long lastBeepTime = 0;

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  Serial.begin(9600);
  pinMode(batteryPin, INPUT);
  pinMode(buzzerPin, OUTPUT);

  for (int i = 0; i < 3; i++) {
    pinMode(trigPins[i], OUTPUT);
    pinMode(echoPins[i], INPUT);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (1);
  }

  if (!bno.begin()) {
    Serial.println("BNO055 not detected.");
    while (1);
  }
  bno.setExtCrystalUse(true);

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Initializing...");
  display.setCursor(0, 12);
  display.print("Battery: ");
  display.print(readBatteryPercentage(batteryPin), 0);
  display.println("%");
  display.display();
  delay(1000);
}

void loop() {
  Serial.println("Loop running");
  handleButton();
  auto_state();
  updateUltrasonic();
  display_logic();
  crash_display();
  delay(200);
}

float readUltrasonic(int trigPin, int echoPin) { //convert signal to distances
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 50000);
  return (duration * 0.0343) / 2;
}

void updateUltrasonic() { //Store distances in list
  for (int i = 0; i < 3; i++) {
    distances[i] = readUltrasonic(trigPins[i], echoPins[i]);
    Serial.print(US_position[i]);
    Serial.print(": ");
    Serial.print(distances[i]);
    Serial.println(" cm");
    delay(100);
  }
}

void handleButton() { //Handles parking button logic
  bool currentState = digitalRead(buttonPin);
  if (lastButtonState == LOW && currentState == HIGH) {
    parkedRequested = true;
  }
  lastButtonState = currentState;
}

void auto_state() { //state switching function, movement threshold defined
  imu::Vector<3> linAccel = bno.getVector(Adafruit_BNO055::VECTOR_LINEARACCEL);
  float linAccX = abs(linAccel.x());
  float linAccY = abs(linAccel.y());

  Serial.print("linAccX: ");
  Serial.println(linAccX);
  Serial.print("linAccY: ");
  Serial.println(linAccY);

  float movementThreshold = 0.5; 
  if (linAccX > movementThreshold) {
    if (state != "Cruising") {
      state = "Cruising";
      Serial.println("State changed to Cruising");
    }
    startTime = millis();
  } else {
    if ((millis() - startTime) >= Stationary_time) {
      if (state != "Stationary") {
        state = "Stationary";
        Serial.println("State changed to Stationary");
      }
      if (parkedRequested) {
        state = "Parked";
        parkedRequested = false;
        Serial.println("Switched to Parked via button press.");
      }
    }
  }

  Serial.print("Current State: ");
  Serial.println(state);
}

void dynamicProximityBeep(float distance) {
  const float minDistance = 50;
  const float maxDistance = 100;
  const int beepTone = 1000;
  const int beepDuration = 50;

  if (distance <= 0 || distance > maxDistance) {
    noTone(buzzerPin);
    return;
  }

  if (distance <= minDistance) {
    tone(buzzerPin, beepTone); // Continuous tone when too close
    return;
  }

  if (distance <= 70) {
    tone(buzzerPin, beepTone, beepDuration);
    delay(50);
  }
  else if (distance <= 90) {
    tone(buzzerPin, beepTone, beepDuration);
    delay(100);
  }
  else { // 90 < distance <= maxDistance
    tone(buzzerPin, beepTone, beepDuration);
    delay(150);
  }
}

float readBatteryPercentage(int analogPin) {
  float raw = analogRead(analogPin);
  float voltage = raw * (5.0 / 1023.0);
  float batteryVoltage = voltage * 2.0; // Adjust based on voltage divider
  float percentage = (batteryVoltage / 9.0) * 100.0;
  percentage = constrain(percentage, 0, 100);
  return percentage;
}

void crash_display() {
  bool crashDetected = CheckCrash();
  bool currentCrashButtonState = digitalRead(buttonPin);

  if (crashDetected && !crashOngoing) { //when crash detected and no user response
    crashOngoing = true;
    crashStartTime = millis();
    buttonpressed = false;
  }

  if (crashOngoing) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("CRASH DETECTED!");
    display.println("Are you OK?");
    display.println("Press button if OK");
    display.display();

    if (lastCrashButtonState == LOW && currentCrashButtonState == HIGH) { //when button pressed while crashed
      buttonpressed = true;
      crashOngoing = false;
      Serial.println("User confirmed OK.");
    }

    if (!buttonpressed && (millis() - crashStartTime >= crash_button_time)) { //when no response for x amount of time
      display.clearDisplay();
      display.setCursor(0, 10);
      display.println("Alerting nearby passerby");
      display.display();
      tone(buzzerPin, 500);
      crashOngoing = false;
    }
    lastCrashButtonState = currentCrashButtonState;
  }
}

bool CheckCrash() {
  imu::Vector<3> linAccel = bno.getVector(Adafruit_BNO055::VECTOR_LINEARACCEL);
  imu::Vector<3> euler = bno.getVector(Adafruit_BNO055::VECTOR_EULER);
  imu::Vector<3> gyro = bno.getVector(Adafruit_BNO055::VECTOR_GYROSCOPE);

  float linAccMag = sqrt(linAccel.x() * linAccel.x() + linAccel.y() * linAccel.y() + linAccel.z() * linAccel.z());
  float pitch = euler.x(), roll = euler.y();
  float gyroMag = sqrt(gyro.x() * gyro.x() + gyro.y() * gyro.y() + gyro.z() * gyro.z());

  const float ACC_THRESHOLD = 5, ANGLE_THRESHOLD = 50.0, GYRO_THRESHOLD = 5.24;
  bool highImpact = linAccMag > ACC_THRESHOLD;
  bool tippedOver = abs(pitch) > ANGLE_THRESHOLD || abs(roll) > ANGLE_THRESHOLD;
  bool rotatedViolently = gyroMag > GYRO_THRESHOLD;

  return highImpact && (tippedOver || rotatedViolently);
}

void display_logic() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("State: ");
  display.println(state);

  if (state == "Cruising") {
    imu::Vector<3> linAccel = bno.getVector(Adafruit_BNO055::VECTOR_LINEARACCEL);
    float ax = linAccel.x();
    float ay = linAccel.y();

    display.setCursor(0, 10);
    display.print("Ax: ");
    display.print(ax, 1);
    display.print(" Ay: ");
    display.print(ay, 1);

    bool dangerDetected = false;
    for (int i = 0; i < 3; i++) {
      if (distances[i] > 0 && distances[i] <= 30) {
        display.setCursor(0, 20);
        display.print("Danger: ");
        display.println(US_position[i]);
        dangerDetected = true;
        break;
      }
    }
    if (!dangerDetected) {
      display.setCursor(0, 20);
      display.println("Safe behind.");
    }

  } else if (state == "Stationary") {
    display.setCursor(0, 12);
    display.println("L   C   R");
    display.setCursor(0, 22);
    display.print(distances[1], 1); display.print(" ");
    display.print(distances[0], 1); display.print(" ");
    display.print(distances[2], 1); display.println(" cm");

  } else if (state == "Parked") {
    display.setCursor(0, 12);
    display.println("Press button to start");
  }

  display.display();
}