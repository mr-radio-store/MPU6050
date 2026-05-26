/*
MPU6050 Gyroscope Sensor

Wire Connection: 
MPU6050 Pin	Arduino Uno/Nano	Arduino Mega	Function
VCC	5V	5V	Power
GND	GND	GND	Ground
SDA	A4	20	I2C Data
SCL	A5	21	I2C Clock

    ✅ Make sure you're powering the MPU6050 with 5V (or 3.3V if module supports only 3.3V)
    Most breakout boards include a voltage regulator, so 5V is usually safe.
*/

#include <Wire.h>

const int MPU = 0x68;

float accX, accY, accZ;
float gyroX, gyroY, gyroZ;
float accAngleX, accAngleY, gyroAngleX, gyroAngleY, yaw;
float roll, pitch;
float accErrorX, accErrorY, gyroErrorX, gyroErrorY, gyroErrorZ;
float elapsedTime, currentTime, previousTime;

int c = 0;

void calculateIMUErrors();  // Function declaration (fixes problem 1)

void setup() {
  Serial.begin(19200);
  Wire.begin();

  Wire.beginTransmission(MPU);
  Wire.write(0x6B);
  Wire.write(0x00);
  Wire.endTransmission(true);

  delay(1000); // Stabilize
  calculateIMUErrors(); // Call after it's declared
  previousTime = millis();
}

void loop() {
  // Read accelerometer
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, 6, true);

  accX = (Wire.read() << 8 | Wire.read()) / 16384.0;
  accY = (Wire.read() << 8 | Wire.read()) / 16384.0;
  accZ = (Wire.read() << 8 | Wire.read()) / 16384.0;

  accAngleX = atan(accY / sqrt(accX * accX + accZ * accZ)) * 180 / PI - accErrorX;
  accAngleY = atan(-accX / sqrt(accY * accY + accZ * accZ)) * 180 / PI - accErrorY;

  previousTime = currentTime;
  currentTime = millis();
  elapsedTime = (currentTime - previousTime) / 1000.0;

  // Read gyroscope
  Wire.beginTransmission(MPU);
  Wire.write(0x43);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU, 6, true);

  gyroX = (Wire.read() << 8 | Wire.read()) / 131.0;
  gyroY = (Wire.read() << 8 | Wire.read()) / 131.0;
  gyroZ = (Wire.read() << 8 | Wire.read()) / 131.0;

  gyroX += gyroErrorX;
  gyroY += gyroErrorY;
  gyroZ += gyroErrorZ;

  gyroAngleX += gyroX * elapsedTime;
  gyroAngleY += gyroY * elapsedTime;
  yaw += gyroZ * elapsedTime;

  // Complementary filter
  roll = 0.96 * gyroAngleX + 0.04 * accAngleX;
  pitch = 0.96 * gyroAngleY + 0.04 * accAngleY;

  char buffer[60];
  sprintf(buffer, "Roll: %.2f | Pitch: %.2f | Yaw: %.2f", roll, pitch, yaw);
  Serial.println(buffer);

  delay(10);
}

// Now define the function
void calculateIMUErrors() {
  while (c < 200) {
    Wire.beginTransmission(MPU);
    Wire.write(0x3B);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU, 6, true);
    accX = (Wire.read() << 8 | Wire.read()) / 16384.0;
    accY = (Wire.read() << 8 | Wire.read()) / 16384.0;
    accZ = (Wire.read() << 8 | Wire.read()) / 16384.0;

    accErrorX += atan(accY / sqrt(accX * accX + accZ * accZ)) * 180 / PI;
    accErrorY += atan(-accX / sqrt(accY * accY + accZ * accZ)) * 180 / PI;
    c++;
  }

  accErrorX /= 200;
  accErrorY /= 200;
  c = 0;

  while (c < 200) {
    Wire.beginTransmission(MPU);
    Wire.write(0x43);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU, 6, true);
    gyroX = Wire.read() << 8 | Wire.read();
    gyroY = Wire.read() << 8 | Wire.read();
    gyroZ = Wire.read() << 8 | Wire.read();

    gyroErrorX += gyroX / 131.0;
    gyroErrorY += gyroY / 131.0;
    gyroErrorZ += gyroZ / 131.0;
    c++;
  }

  gyroErrorX /= 200;
  gyroErrorY /= 200;
  gyroErrorZ /= 200;
}
