#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// === Sensor and Display Setup ===
Adafruit_BNO055 bno = Adafruit_BNO055(55, 0x28);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
const int buttonPin = 11;
void setup() {

  Serial.begin(9600);
  delay(1000);

  // Initialize BNO055
  if (!bno.begin()) {
    Serial.println("BNO055 not detected.");
    while (1);
  }
  bno.setExtCrystalUse(true);

  // Initialize SSD1306 OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 OLED not found.");
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);              // 6x8 pixel characters
  display.setTextColor(SSD1306_WHITE); // White text
  display.display();
}

void loop() {
  // Read linear acceleration from BNO055
  imu::Vector<3> linAcc = bno.getVector(Adafruit_BNO055::VECTOR_LINEARACCEL);

  // Prepare OLED content
  display.clearDisplay();

  display.setCursor(0, 25);
  display.print("LinAcc X: ");
  display.print(linAcc.x(), 2);  // Two decimal places

  display.setCursor(0, 40);
  display.print("LinAcc Y: ");
  display.print(linAcc.y(), 2);  // Two decimal places

  display.display();

  delay(200);  // Refresh every 200ms
}
bool checkCrash() {
  // Fetch linear acceleration (gravity-compensated)
  imu::Vector<3> linAccel = bno.getVector(Adafruit_BNO055::VECTOR_LINEARACCEL);

  // Fetch Euler angles (orientation)
  imu::Vector<3> euler = bno.getVector(Adafruit_BNO055::VECTOR_EULER);

  // Fetch angular velocity (gyroscope)
  imu::Vector<3> gyro = bno.getVector(Adafruit_BNO055::VECTOR_GYROSCOPE);

  // --- Calculate metrics ---
  float linAccMag = sqrt(linAccel.x() * linAccel.x() + 
                         linAccel.y() * linAccel.y() + 
                         linAccel.z() * linAccel.z());

  float pitch = euler.x();  // or use euler.y() depending on orientation
  float roll  = euler.y();  // pitch and roll might be swapped depending on axes
  float yaw   = euler.z();  // yaw is usually heading

  float gyroMag = sqrt(gyro.x() * gyro.x() + 
                       gyro.y() * gyro.y() + 
                       gyro.z() * gyro.z());

  // --- Define thresholds ---
  const float ACC_THRESHOLD = 12.0;      // m/s^2
  const float ANGLE_THRESHOLD = 50.0;    // degrees
  const float GYRO_THRESHOLD = 5.24;      // rad/s ~ 300 deg/s

  // --- Crash logic ---
  bool highImpact = linAccMag > ACC_THRESHOLD;
  bool tippedOver = abs(pitch) > ANGLE_THRESHOLD || abs(roll) > ANGLE_THRESHOLD;
  bool rotatedViolently = gyroMag > GYRO_THRESHOLD;

  // Combine conditions
  if (highImpact && (tippedOver || rotatedViolently)) { 
    Serial.println("CRASH DETECTED!");
    return true;
  }

  return false;
}