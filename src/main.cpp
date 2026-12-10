#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>

#include "web.h"
#include "wifi_config.h"

// ===== PIN =====
// motor kiri
#define PWMA 4
#define AIN2 5
#define AIN1 6
// motor kanan
#define BIN1 15
#define BIN2 16
#define PWMB 17
#define STBY 7

#define ENC_KIRI_A 11
#define ENC_KIRI_B 12
#define ENC_KANAN_A 13
#define ENC_KANAN_B 14

#define SDA_PIN 21
#define SCL_PIN 47

#define BATERAI_PIN 1  // pembagi tegangan 100k 33k
#define TOMBOL_BOOT 0
#define TOMBOL_START 2  // push button atas
#define LED_PIN 48

// ===== KONSTANTA =====
#define MPU_ADDR 0x68
#define JARI_JARI_RODA 0.0335  // roda 67mm
#define COUNT_PER_PUTARAN 418  // hasil kalibrasi
#define FAKTOR_BATERAI 4.03
#define BATERAI_MIN 6.4
#define PERIODE_MS 5  // 200Hz
#define DT 0.005

// ===== PARAMETER (bisa diubah dari web) =====
// hasil tuning
float kp = 9;
float ki = 0;
float kd = 0.2;
float kv = 20;
float kvi = 10;
float kBelok = 0.5;
float kBelokFF = 0.25;
float alpha = 0.98;
float pwmMaks = 90;
float deadband = 1.5;
float sudutMati = 25;     // lebih dari ini = jatuh
float sudutNol = -1.982;  // diset dari web
float akselMaks = 0.6;
float akselBelokMaks = 360;

Preferences memori;

// dipake bareng task kontrol sama web
volatile long countKiri = 0;
volatile long countKanan = 0;

volatile bool aktif = false;
volatile bool jalan = false;
volatile float sudut = 0;
volatile float sudutRaw = 0;
volatile float gyroY = 0;
volatile float gyroZ = 0;
volatile float kecepatan = 0;
volatile float setpoint = 0;
volatile float pwm = 0;
volatile float pwmBelok = 0;
volatile float tegangan = 0;
volatile float perintahMaju = 0;
volatile float perintahBelok = 0;
volatile unsigned long waktuPerintah = 0;
volatile unsigned long errorIMU = 0;
const char* volatile pesan = "baru nyala, pencet MULAI atau tombol";

float biasGyroX = 0;
float biasGyroZ = 0;

// log 10 detik terakhir buat didownload
struct Data {
  unsigned long ms;
  float sudut, gyro, setpoint, pwm, belok, kecepatan, gyroZ;
};
#define JUMLAH_DATA 1000
Data rekaman[JUMLAH_DATA];
int indexRekaman = 0;
bool rekamanPenuh = false;

// ===== ENCODER =====
// encoder x4, tabel dari state lama + state baru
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

// ===== MPU6050 =====
bool tulisMPU(byte reg, byte nilai) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(nilai);
  return Wire.endTransmission() == 0;
}

bool mulaiMPU() {
  bool ok = true;
  ok = ok && tulisMPU(0x6B, 0x01);
  ok = ok && tulisMPU(0x1A, 3);  // DLPF 42Hz
  ok = ok && tulisMPU(0x19, 0);
  ok = ok && tulisMPU(0x1B, 0x08);  // gyro 500dps
  ok = ok && tulisMPU(0x1C, 0x00);  // accel 2g
  return ok;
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

// ===== MOTOR =====
void satuMotor(int channel, int in1, int in2, float persen) {
  persen = constrain(persen, -pwmMaks, pwmMaks);
  if (persen > 0) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else if (persen < 0) {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
  }
  ledcWrite(channel, fabs(persen) * 10.23);
}

// positif = maju
void gerakMotor(float kiri, float kanan) {
  satuMotor(0, AIN1, AIN2, kiri);
  satuMotor(1, BIN1, BIN2, kanan);
}

void matikan(const char* alasan) {
  aktif = false;
  jalan = false;
  pesan = alasan;
}

float bacaBaterai() {
  return analogReadMilliVolts(BATERAI_PIN) / 1000.0 * FAKTOR_BATERAI;
}

void simpanParameter() {
  memori.putFloat("kp", kp);
  memori.putFloat("ki", ki);
  memori.putFloat("kd", kd);
  memori.putFloat("kv", kv);
  memori.putFloat("kvi", kvi);
  memori.putFloat("kBelok", kBelok);
  memori.putFloat("kBelokFF", kBelokFF);
  memori.putFloat("alpha", alpha);
  memori.putFloat("pwmMaks", pwmMaks);
  memori.putFloat("deadband", deadband);
  memori.putFloat("sudutMati", sudutMati);
  memori.putFloat("sudutNol", sudutNol);
  memori.putFloat("akselMaks", akselMaks);
}

void bacaParameter() {
  kp = memori.getFloat("kp", kp);
  ki = memori.getFloat("ki", ki);
  kd = memori.getFloat("kd", kd);
  kv = memori.getFloat("kv", kv);
  kvi = memori.getFloat("kvi", kvi);
  kBelok = memori.getFloat("kBelok", kBelok);
  kBelokFF = memori.getFloat("kBelokFF", kBelokFF);
  alpha = memori.getFloat("alpha", alpha);
  pwmMaks = memori.getFloat("pwmMaks", pwmMaks);
  deadband = memori.getFloat("deadband", deadband);
  sudutMati = memori.getFloat("sudutMati", sudutMati);
  sudutNol = memori.getFloat("sudutNol", sudutNol);
  akselMaks = memori.getFloat("akselMaks", akselMaks);
}

// ===== TASK KONTROL =====
void taskKontrol(void* param) {
  TickType_t waktuBangun = xTaskGetTickCount();

  long countKiriLama = 0, countKananLama = 0;
  float integralKecepatan = 0;
  float integralSudut = 0;
  float targetMaju = 0;
  float targetBelok = 0;
  bool awal = true;
  unsigned long mulaiTegak = 0;
  unsigned long mulaiLemah = 0;
  int gagalBaca = 0;
  int samaTerus = 0;
  int16_t dataLama[7] = {0};
  int sisaRekam = 100;
  bool pernahAktif = false;
  unsigned long waktuRekam = 0;

  while (true) {
    vTaskDelayUntil(&waktuBangun, pdMS_TO_TICKS(PERIODE_MS));

    int16_t m[7];
    if (!bacaMPU(m)) {
      errorIMU++;
      gagalBaca++;
      if (gagalBaca >= 5) {
        matikan("IMU gagal dibaca");
        gerakMotor(0, 0);
        digitalWrite(STBY, LOW);
        mulaiMPU();
        gagalBaca = 0;
      }
      continue;
    }
    gagalBaca = 0;

    // kadang MPU ke-reset kena noise motor, datanya jadi sama terus dan robot kabur
    bool sama = true;
    for (int i = 0; i < 7; i++) {
      if (i == 3) continue;
      if (m[i] != dataLama[i]) sama = false;
      dataLama[i] = m[i];
    }
    if (sama)
      samaTerus++;
    else
      samaTerus = 0;
    if (samaTerus >= 10) {
      matikan("IMU hang, motor dimatiin dan IMU di-restart");
      digitalWrite(STBY, LOW);
      gerakMotor(0, 0);
      errorIMU++;
      mulaiMPU();
      samaTerus = 0;
      awal = true;
      continue;
    }

    // complementary filter
    float sudutAccel = atan2(m[1], m[2]) * RAD_TO_DEG - sudutNol;
    float gyro = (m[4] - biasGyroX) / 65.5;
    gyroZ = (m[6] - biasGyroZ) / 65.5;
    if (awal) {
      sudut = sudutAccel;
      awal = false;
    } else {
      sudut = alpha * (sudut + gyro * DT) + (1 - alpha) * sudutAccel;
    }
    sudutRaw = sudutAccel;
    gyroY = gyro;

    // kecepatan
    long cKiri = -countKiri;  // encoder kiri kebalik
    long cKanan = countKanan;
    float putaran = ((cKiri - countKiriLama) + (cKanan - countKananLama)) / 2.0 / COUNT_PER_PUTARAN;
    float v = putaran * 2 * PI * JARI_JARI_RODA / DT;
    countKiriLama = cKiri;
    countKananLama = cKanan;
    kecepatan = 0.8 * kecepatan + 0.2 * v;

    tegangan = 0.995 * tegangan + 0.005 * bacaBaterai();
    if (tegangan < BATERAI_MIN) {
      if (mulaiLemah == 0)
        mulaiLemah = millis();
      else if (millis() - mulaiLemah > 2000)
        matikan("baterai di bawah 6.4 V, cas dulu");
    } else {
      mulaiLemah = 0;
    }

    // remote putus
    if (millis() - waktuPerintah > 500) {
      perintahMaju = 0;
      perintahBelok = 0;
    }

    if (!jalan) {
      // nunggu robot tegak 0.5 detik
      if (aktif && fabs(sudut) < 5) {
        if (mulaiTegak == 0) mulaiTegak = millis();
        if (millis() - mulaiTegak > 500) {
          jalan = true;
          integralKecepatan = 0;
          integralSudut = 0;
          targetMaju = 0;
          targetBelok = 0;
          pesan = "balancing";
        }
      } else {
        mulaiTegak = 0;
      }
    } else if (!aktif || fabs(sudut) > sudutMati) {
      jalan = false;
      mulaiTegak = 0;
      if (aktif) pesan = "robot jatuh, motor mati. Berdiriin lagi";
    }

    float pwmTegak = 0;
    float pwmPutar = 0;
    if (jalan) {
      targetMaju += constrain(perintahMaju - targetMaju, -akselMaks * DT, akselMaks * DT);
      targetBelok += constrain(perintahBelok - targetBelok, -akselBelokMaks * DT, akselBelokMaks * DT);

      // PI kecepatan
      float errorKecepatan = kecepatan - targetMaju;
      integralKecepatan += errorKecepatan * DT;
      integralKecepatan = constrain(integralKecepatan, -3, 3);
      setpoint = -(kv * errorKecepatan + kvi * integralKecepatan);

      // PID sudut
      float error = sudut - setpoint;
      integralSudut += error * DT;
      integralSudut = constrain(integralSudut, -200, 200);
      pwmTegak = kp * error + ki * integralSudut + kd * gyro;

      // deadband
      pwmTegak += deadband * constrain(pwmTegak / 2, -1, 1);
      pwmTegak = constrain(pwmTegak, -pwmMaks, pwmMaks);

      // belok
      pwmPutar = kBelok * (targetBelok - gyroZ) + kBelokFF * targetBelok;
      pwmPutar = constrain(pwmPutar, -50, 50);
    }
    pwm = pwmTegak;
    pwmBelok = pwmPutar;
    digitalWrite(STBY, jalan ? HIGH : LOW);
    gerakMotor(pwm - pwmBelok, pwm + pwmBelok);

    // logging, berhenti 1 detik setelah stop
    if (aktif || jalan || !pernahAktif) sisaRekam = 100;
    if (aktif) pernahAktif = true;
    if (sisaRekam > 0 && millis() - waktuRekam >= 10) {
      waktuRekam = millis();
      if (!aktif && !jalan) sisaRekam--;
      Data d = {millis(), sudut, gyro, setpoint, pwm, pwmBelok, kecepatan, gyroZ};
      rekaman[indexRekaman] = d;
      indexRekaman++;
      if (indexRekaman >= JUMLAH_DATA) {
        indexRekaman = 0;
        rekamanPenuh = true;
      }
    }
  }
}

// ===== WEB =====
WebServer server(80);

String jsonParameter() {
  String s = "{";
  s += "\"kp\":" + String(kp, 4);
  s += ",\"ki\":" + String(ki, 4);
  s += ",\"kd\":" + String(kd, 4);
  s += ",\"kv\":" + String(kv, 4);
  s += ",\"kvi\":" + String(kvi, 4);
  s += ",\"kBelok\":" + String(kBelok, 4);
  s += ",\"kBelokFF\":" + String(kBelokFF, 4);
  s += ",\"alpha\":" + String(alpha, 4);
  s += ",\"pwmMaks\":" + String(pwmMaks, 4);
  s += ",\"deadband\":" + String(deadband, 4);
  s += ",\"sudutMati\":" + String(sudutMati, 4);
  s += ",\"sudutNol\":" + String(sudutNol, 4);
  s += ",\"akselMaks\":" + String(akselMaks, 4);
  s += "}";
  return s;
}

String jsonStatus() {
  char buf[400];
  snprintf(buf, sizeof(buf),
           "{\"aktif\":%d,\"jalan\":%d,\"pesan\":\"%s\",\"sudut\":%.2f,\"gyro\":%.1f,\"kecepatan\":%.3f,"
           "\"pwm\":%.1f,\"setpoint\":%.2f,\"baterai\":%.2f,\"encKiri\":%ld,\"encKanan\":%ld,\"errorIMU\":%lu,"
           "\"rssi\":%d,\"ms\":%lu}",
           aktif, jalan, pesan, sudut, gyroY, kecepatan, pwm, setpoint, tegangan,
           -countKiri, countKanan, errorIMU, WiFi.RSSI(), millis());
  return String(buf);
}

void kirimJson(String isi) {
  server.send(200, "application/json", isi);
}

bool ambilParameter(const char* nama, float& variabel) {
  if (server.hasArg(nama)) {
    variabel = server.arg(nama).toFloat();
    return true;
  }
  return false;
}

void halamanParameter() {
  if (server.hasArg("reset")) {
    matikan("reset parameter");
    memori.clear();
    server.send(200, "text/plain", "ok");
    delay(200);
    ESP.restart();
  }
  bool berubah = false;
  berubah |= ambilParameter("kp", kp);
  berubah |= ambilParameter("ki", ki);
  berubah |= ambilParameter("kd", kd);
  berubah |= ambilParameter("kv", kv);
  berubah |= ambilParameter("kvi", kvi);
  berubah |= ambilParameter("kBelok", kBelok);
  berubah |= ambilParameter("kBelokFF", kBelokFF);
  berubah |= ambilParameter("alpha", alpha);
  berubah |= ambilParameter("pwmMaks", pwmMaks);
  berubah |= ambilParameter("deadband", deadband);
  berubah |= ambilParameter("sudutMati", sudutMati);
  berubah |= ambilParameter("sudutNol", sudutNol);
  berubah |= ambilParameter("akselMaks", akselMaks);
  if (berubah) simpanParameter();
  kirimJson(jsonParameter());
}

void halamanStart() {
  if (tegangan < BATERAI_MIN) {
    server.send(409, "text/plain", "baterai lemah");
    return;
  }
  aktif = true;
  pesan = "aktif, berdiriin robotnya";
  kirimJson(jsonStatus());
}

void halamanStop() {
  matikan("di-stop dari HP");
  kirimJson(jsonStatus());
}

void halamanGerak() {
  perintahMaju = constrain(server.arg("maju").toFloat(), -0.5, 0.5);
  perintahBelok = constrain(server.arg("belok").toFloat(), -180, 180);
  waktuPerintah = millis();
  kirimJson(jsonStatus());
}

void halamanNol() {
  sudutNol += sudut;
  simpanParameter();
  kirimJson(jsonParameter());
}

void halamanRekaman() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv", "ms,sudut,gyro,setpoint,pwm,belok,kecepatan,gyroZ\n");
  int mulai = rekamanPenuh ? indexRekaman : 0;
  int jumlah = rekamanPenuh ? JUMLAH_DATA : indexRekaman;
  String potongan = "";
  for (int i = 0; i < jumlah; i++) {
    Data d = rekaman[(mulai + i) % JUMLAH_DATA];
    char baris[100];
    snprintf(baris, sizeof(baris), "%lu,%.2f,%.1f,%.2f,%.1f,%.1f,%.3f,%.1f\n",
             d.ms, d.sudut, d.gyro, d.setpoint, d.pwm, d.belok, d.kecepatan, d.gyroZ);
    potongan += baris;
    if (potongan.length() > 1400) {
      server.sendContent(potongan);
      potongan = "";
    }
  }
  server.sendContent(potongan);
  server.sendContent("");
}

void mulaiServer() {
  server.on("/", []() { server.send_P(200, "text/html", HALAMAN_WEB); });
  server.on("/status", []() { kirimJson(jsonStatus()); });
  server.on("/parameter", halamanParameter);
  server.on("/start", halamanStart);
  server.on("/stop", halamanStop);
  server.on("/gerak", halamanGerak);
  server.on("/nol", halamanNol);
  server.on("/rekaman.csv", halamanRekaman);
  server.begin();
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);

  // motor
  pinMode(AIN1, OUTPUT);
  pinMode(AIN2, OUTPUT);
  pinMode(BIN1, OUTPUT);
  pinMode(BIN2, OUTPUT);
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, LOW);
  ledcSetup(0, 20000, 10);  // 20kHz 10bit
  ledcAttachPin(PWMA, 0);
  ledcSetup(1, 20000, 10);
  ledcAttachPin(PWMB, 1);
  gerakMotor(0, 0);

  // encoder
  pinMode(ENC_KIRI_A, INPUT_PULLUP);
  pinMode(ENC_KIRI_B, INPUT_PULLUP);
  pinMode(ENC_KANAN_A, INPUT_PULLUP);
  pinMode(ENC_KANAN_B, INPUT_PULLUP);
  attachInterrupt(ENC_KIRI_A, encoderKiri, CHANGE);
  attachInterrupt(ENC_KIRI_B, encoderKiri, CHANGE);
  attachInterrupt(ENC_KANAN_A, encoderKanan, CHANGE);
  attachInterrupt(ENC_KANAN_B, encoderKanan, CHANGE);

  pinMode(TOMBOL_BOOT, INPUT_PULLUP);
  pinMode(TOMBOL_START, INPUT_PULLUP);

  analogSetPinAttenuation(BATERAI_PIN, ADC_11db);
  tegangan = bacaBaterai();

  memori.begin("robot");
  bacaParameter();

  // MPU kadang telat nyala, coba berkali kali
  Wire.begin(SDA_PIN, SCL_PIN, 400000);
  bool imuOk = false;
  for (int i = 0; i < 40; i++) {
    if (mulaiMPU()) {
      imuOk = true;
      break;
    }
    delay(50);
  }
  Serial.println();
  Serial.println(imuOk ? "IMU OK" : "IMU nggak kebaca, cek kabel");
  Serial.print("Baterai: ");
  Serial.println(tegangan);

  // bias gyro, robot harus diem
  delay(100);
  long totalX = 0, totalZ = 0;
  int n = 0;
  int16_t m[7];
  for (int i = 0; i < 400; i++) {
    if (bacaMPU(m)) {
      totalX += m[4];
      totalZ += m[6];
      n++;
    }
    delay(2);
  }
  if (n > 0) {
    biasGyroX = (float)totalX / n;
    biasGyroZ = (float)totalZ / n;
  }

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_NAMA, WIFI_PASSWORD);
  mulaiServer();

  xTaskCreatePinnedToCore(taskKontrol, "kontrol", 4096, NULL, 5, NULL, 1);
}

// ===== LOOP =====
bool wifiSiap = false;
bool tombolLama = HIGH;
unsigned long waktuTombol = 0;
unsigned long waktuTekan = 0;
unsigned long waktuLed = 0;
unsigned long waktuPlotter = 0;
unsigned long waktuKedip = 0;

void loop() {
  server.handleClient();
  ArduinoOTA.handle();

  if (!wifiSiap && WiFi.status() == WL_CONNECTED) {
    wifiSiap = true;
    MDNS.begin("robot");
    ArduinoOTA.setHostname("robot");
    ArduinoOTA.onStart([]() { matikan("lagi update program lewat WiFi"); });
    ArduinoOTA.begin();
    Serial.print("WiFi connect, buka http://");
    Serial.println(WiFi.localIP());
  }

  // tombol start/stop
  bool tombol = digitalRead(TOMBOL_BOOT) && digitalRead(TOMBOL_START);
  if (tombol == LOW && tombolLama == HIGH) {
    waktuTekan = millis();
  }
  if (tombol == HIGH && tombolLama == LOW && millis() - waktuTombol > 300) {
    waktuTombol = millis();
    unsigned long lama = millis() - waktuTekan;
    if (lama >= 1500) {
      if (!aktif) {
        sudutNol += sudut;
        simpanParameter();
        pesan = "center dari tombol";
        waktuKedip = millis();
      }
    } else if (aktif) {
      matikan("di-stop pakai tombol");
    } else if (tegangan >= BATERAI_MIN) {
      aktif = true;
      pesan = "aktif, berdiriin robotnya";
    }
  }
  tombolLama = tombol;

  // merah mati, biru nunggu, hijau jalan
  if (millis() - waktuLed > 200) {
    waktuLed = millis();
    if (waktuKedip > 0 && millis() - waktuKedip < 1000) {
      if ((millis() / 200) % 2 == 0)
        neopixelWrite(LED_PIN, 0, 0, 20);
      else
        neopixelWrite(LED_PIN, 0, 0, 0);
    } else if (!aktif)
      neopixelWrite(LED_PIN, 20, 0, 0);
    else if (!jalan)
      neopixelWrite(LED_PIN, 0, 0, 20);
    else
      neopixelWrite(LED_PIN, 0, 20, 0);
  }

  // serial plotter
  if (millis() - waktuPlotter >= 20) {
    waktuPlotter = millis();
    Serial.print(">sudut_raw:");
    Serial.print(sudutRaw);
    Serial.print(",sudut_filter:");
    Serial.print(sudut);
    Serial.print(",setpoint:");
    Serial.print(setpoint);
    Serial.print("\r\n");
  }

  delay(1);
}
