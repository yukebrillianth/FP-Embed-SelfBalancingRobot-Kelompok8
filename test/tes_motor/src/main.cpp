// Tes arah motor, PWM, sama encoder lewat Serial Monitor
// Perintah (ketik terus Enter):
//   L 30   motor kiri PWM 30% selama 1 detik (minus = mundur)
//   R 30   motor kanan
//   B 30   dua duanya
//   e      reset hitungan encoder
//   d      cari deadband (PWM naik pelan sampai roda mulai muter)
// Roda harus diangkat dulu! Kalau PWM positif roda muter mundur, tuker kabel motornya
#include <Arduino.h>

#define PWMA 4
#define AIN2 5
#define AIN1 6
#define STBY 7
#define BIN1 15
#define BIN2 16
#define PWMB 17
#define ENC_KIRI_A 11
#define ENC_KIRI_B 12
#define ENC_KANAN_A 13
#define ENC_KANAN_B 14
#define BATERAI_PIN 1

volatile long countKiri = 0;
volatile long countKanan = 0;
const int tabelEncoder[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

void IRAM_ATTR encoderKiri() {
  static int state = 0;
  state = ((state << 2) | (digitalRead(ENC_KIRI_A) << 1) | digitalRead(ENC_KIRI_B)) & 15;
  countKiri += tabelEncoder[state];
}

void IRAM_ATTR encoderKanan() {
  static int state = 0;
  state = ((state << 2) | (digitalRead(ENC_KANAN_A) << 1) | digitalRead(ENC_KANAN_B)) & 15;
  countKanan += tabelEncoder[state];
}

void satuMotor(int channel, int in1, int in2, float persen) {
  persen = constrain(persen, -60, 60);  // dibatesin buat tes
  digitalWrite(in1, persen > 0);
  digitalWrite(in2, persen < 0);
  ledcWrite(channel, fabs(persen) * 10.23);
}

void motor(char mana, float persen) {
  digitalWrite(STBY, HIGH);
  if (mana == 'L' || mana == 'B') satuMotor(0, AIN1, AIN2, persen);
  if (mana == 'R' || mana == 'B') satuMotor(1, BIN1, BIN2, persen);
}

void stopMotor() {
  satuMotor(0, AIN1, AIN2, 0);
  satuMotor(1, BIN1, BIN2, 0);
  digitalWrite(STBY, LOW);
}

float baterai() {
  return analogReadMilliVolts(BATERAI_PIN) / 1000.0 * 4.03;
}

void printEncoder() {
  Serial.print("encoder kiri: ");
  Serial.print(countKiri);
  Serial.print("  kanan: ");
  Serial.println(countKanan);
}

void cariDeadband() {
  // roda kiri aja, PWM dinaikin 0.5% tiap 200 ms
  countKiri = 0;
  for (float p = 0; p <= 30; p += 0.5) {
    motor('L', p);
    delay(200);
    if (abs(countKiri) > 20) {
      Serial.print("roda mulai muter di PWM ");
      Serial.print(p);
      Serial.println(" %");
      break;
    }
  }
  stopMotor();
}

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  ledcSetup(0, 20000, 10);
  ledcAttachPin(PWMA, 0);
  ledcSetup(1, 20000, 10);
  ledcAttachPin(PWMB, 1);
  stopMotor();

  pinMode(ENC_KIRI_A, INPUT_PULLUP);
  pinMode(ENC_KIRI_B, INPUT_PULLUP);
  pinMode(ENC_KANAN_A, INPUT_PULLUP);
  pinMode(ENC_KANAN_B, INPUT_PULLUP);
  attachInterrupt(ENC_KIRI_A, encoderKiri, CHANGE);
  attachInterrupt(ENC_KIRI_B, encoderKiri, CHANGE);
  attachInterrupt(ENC_KANAN_A, encoderKanan, CHANGE);
  attachInterrupt(ENC_KANAN_B, encoderKanan, CHANGE);
  analogSetPinAttenuation(BATERAI_PIN, ADC_11db);

  delay(500);
  Serial.print("baterai: ");
  Serial.print(baterai());
  Serial.println(" V");
  Serial.println("perintah: L 30 / R 30 / B 30 / e / d");
}

void loop() {
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    if (s.length() == 0) return;
    char c = toupper(s[0]);

    if (baterai() < 6.4 && c != 'E') {
      Serial.println("baterai lemah / saklar belum nyala");
      return;
    }

    if (c == 'L' || c == 'R' || c == 'B') {
      float persen = s.substring(1).toFloat();
      long kiriAwal = countKiri, kananAwal = countKanan;
      motor(c, persen);
      delay(1000);
      stopMotor();
      Serial.print("1 detik PWM ");
      Serial.print(persen);
      Serial.print("% -> encoder kiri ");
      Serial.print(countKiri - kiriAwal);
      Serial.print(", kanan ");
      Serial.println(countKanan - kananAwal);
    } else if (c == 'E') {
      countKiri = 0;
      countKanan = 0;
      Serial.println("encoder di-reset, coba puter roda 1 putaran pakai tangan");
    } else if (c == 'D') {
      cariDeadband();
    }
  }

  static unsigned long waktu = 0;
  if (millis() - waktu > 1000) {
    waktu = millis();
    printEncoder();
  }
}
