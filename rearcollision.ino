#include <Wire.h> 
#include <Adafruit_Sensor.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Ultrasonic sensor pins
const int trigPins[3] = {9, 7, 5};   // Centre910, Left78, Right56
const int echoPins[3] = {10, 8, 6};
float distances[3];
String US_position[3] = {"Centre", "Left", "Right"};

String state = "cruising";  // Static state for testing

void setup() {
  Serial.begin(9600);

  for (int i = 0; i < 3; i++) {
    pinMode(trigPins[i], OUTPUT);
    pinMode(echoPins[i], INPUT);
  }

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Ultrasonic Test");
  display.display();
  delay(1000);
}

void loop() {
  // Read distances from all sensors
  for (int i = 0; i < 3; i++) {
    distances[i] = readUltrasonic(trigPins[i], echoPins[i]);
    delay(50);  // Reduce crosstalk
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Distances (cm):");

  display.setCursor(0, 12);
  display.print("L: ");
  display.print(distances[1], 1);

  display.setCursor(64, 12);
  display.print("R: ");
  display.print(distances[2], 1);

  display.setCursor(0, 24);
  display.print("C: ");
  display.print(distances[0], 1);

  // Display warnings if any
  int y = 36;
  bool danger = false;
  for (int i = 0; i < 3; i++) {
    if (distances[i] <= 30 && distances[i] > 0) {
      display.setCursor(0, y);
      display.print("Danger: ");
      display.println(US_position[i]);
      y += 10;
      danger = true;
    }
  }

  if (!danger) {
    display.setCursor(0, y);
    display.println("Safe. Stay alert.");
  }

  display.display();

  // Serial debug
  Serial.print("Distances -> ");
  Serial.print("C: "); Serial.print(distances[0], 1);
  Serial.print(" L: "); Serial.print(distances[1], 1);
  Serial.print(" R: "); Serial.println(distances[2], 1);

  delay(300);
}

float readUltrasonic(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 25000);  // 25ms timeout
  return (duration * 0.0343) / 2;  // Convert to cm
}