// Cek MPU6050: scan I2C, hitung offset gyro, terus print sudut raw vs filter ke Serial Plotter
// Robot taruh diem dulu pas baru nyala (buat ngitung offset)
#include <Arduino.h>
#include <Wire.h>

#define SDA_PIN 21
#define SCL_PIN 47
#define MPU_ADDR 0x68

float offsetGyroX = 0, offsetGyroY = 0, offsetGyroZ = 0;
float sudut = 0;
float alpha = 0.98;
unsigned long waktuLama = 0;

void tulisMPU(byte reg, byte nilai) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(nilai);
  Wire.endTransmission();
}

bool bacaMPU(int16_t data[7]) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)14) != 14) return false;
  for (int i = 0; i < 7; i++) {
    data[i] = (Wire.read() << 8) | Wire.read();
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Wire.begin(SDA_PIN, SCL_PIN, 400000);

  Serial.print("scan I2C:");
  for (byte a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.print(" 0x");
      Serial.print(a, HEX);
    }
  }
  Serial.println();

  tulisMPU(0x6B, 0x01);
  tulisMPU(0x1A, 3);
  tulisMPU(0x1B, 0x08);  // 65.5 per deg/s
  tulisMPU(0x1C, 0x00);

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x75);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)1);
  Serial.print("WHO_AM_I = 0x");
  Serial.println(Wire.read(), HEX);  // harusnya 0x68

  // rata rata 500 data buat offset gyro
  Serial.println("ngitung offset, jangan digerakin...");
  long sx = 0, sy = 0, sz = 0;
  int n = 0;
  int16_t m[7];
  for (int i = 0; i < 500; i++) {
    if (bacaMPU(m)) {
      sx += m[4];
      sy += m[5];
      sz += m[6];
      n++;
    }
    delay(2);
  }
  offsetGyroX = (float)sx / n;
  offsetGyroY = (float)sy / n;
  offsetGyroZ = (float)sz / n;
  Serial.print("offset gyro X Y Z (raw): ");
  Serial.print(offsetGyroX);
  Serial.print(" ");
  Serial.print(offsetGyroY);
  Serial.print(" ");
  Serial.println(offsetGyroZ);

  bacaMPU(m);
  sudut = atan2(m[1], m[2]) * RAD_TO_DEG;
  Serial.print("sudut awal: ");
  Serial.println(sudut);
  delay(2000);
  waktuLama = micros();
}

void loop() {
  int16_t m[7];
  if (!bacaMPU(m)) {
    Serial.println("gagal baca MPU");
    delay(100);
    return;
  }
  float dt = (micros() - waktuLama) / 1000000.0;
  waktuLama = micros();

  float sudutAccel = atan2(m[1], m[2]) * RAD_TO_DEG;
  float gyro = (m[4] - offsetGyroX) / 65.5;
  sudut = alpha * (sudut + gyro * dt) + (1 - alpha) * sudutAccel;

  Serial.print("sudut_raw:");
  Serial.print(sudutAccel);
  Serial.print(",sudut_filter:");
  Serial.println(sudut);
  delay(10);
}
