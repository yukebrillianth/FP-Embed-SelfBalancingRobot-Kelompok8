# Self-Balancing Robot

## 1. Judul dan Identitas Kelompok

**Self-Balancing Robot, Kelompok 8**

| Nama | NRP |
|---|---|
| Yuke Brilliant Hestiavin | 5024241016 |
| Naufal Ahimsa Raushanfekr | 5024241018 |
| Rozaq Nafi'ul Hafidz | 5024241072 |

![Robot](assets/render_robot.png)

## 2. Latar Belakang dan Tujuan

Robot beroda dua pada dasarnya sama kayak inverted pendulum (pendulum terbalik). Titik beratnya ada di atas sumbu roda, jadi kalau dibiarkan pasti jatuh. Supaya tetap berdiri, robot harus terus ngukur kemiringannya dan menggerakkan roda ke arah jatuhnya, mirip kayak kita nyeimbangin sapu di telapak tangan.

Tujuan project ini:
- Robot bisa berdiri sendiri tanpa penyangga
- Robot bisa maju dan belok tanpa jatuh, dikontrol dari HP
- Target: bisa nyelesaiin lintasan sampai check point 3, dengan kecepatan maju sekitar 0.2 sampai 0.3 m/s

## 3. Spesifikasi Hardware dan Bill of Materials (BOM)

| No | Komponen | Jumlah | Harga |
|---|---|---|---|
| 1 | ESP32-S3 (YD-ESP32-S3 N16R8) | 1 | Rp ... |
| 2 | MPU6050 (modul GY-521) | 1 | Rp ... |
| 3 | Motor driver TB6612FNG | 1 | Rp ... |
| 4 | Motor JGA25-370 12V 620 rpm + encoder | 2 | Rp ... |
| 5 | Roda 67 mm + coupling kuningan 4 mm | 2 | Rp ... |
| 6 | Baterai 18650 + holder 2 slot | 2 + 1 | Rp ... |
| 7 | Buck converter MP1584 | 1 | Rp ... |
| 8 | Saklar KCD1, fuse 5A, push button 16 mm | 1 | Rp ... |
| 9 | PCB bolong 7x9 cm, header, resistor 100k + 33k, kapasitor 470uF + 100nF, dioda 1N5819 | 1 set | Rp ... |
| 10 | Spacer kuningan M3 (30 mm, 25 mm), spacer nylon M3 10 mm, baut, kabel | secukupnya | Rp ... |
| 11 | Chassis 3D print PLA (3 bagian, sekitar 94 g) | 1 | Rp ... |
| | **Total** | | **Rp ...** |

Spesifikasi robot:
- Lebar total sekitar 196 mm (batas 200 mm): body bawah 130 mm + roda 33 mm tiap sisi (diukur dari dinding sampai sisi luar roda), tinggi sekitar 132 mm (batas 300 mm)
- Chassis 3 tingkat: bawah buat motor, tengah buat PCB, atas buat baterai. Bawah ke tengah pakai spacer 30 mm, tengah ke atas pakai spacer 25 mm + 30 mm yang ditumpuk (55 mm). Perfboard dipasang di atas spacer nylon 10 mm biar solderan di bawahnya ga nyentuh deck. Baterai sengaja ditaruh paling atas, pas di atas sumbu roda
- File desain ada di [assets/cad](assets/cad)

## 4. Arsitektur Sistem dan Wiring Diagram

### Blok diagram

![Blok diagram](assets/blok_diagram.png)

### Wiring diagram

![Wiring diagram](assets/wiring_diagram.png)

Semua komponen disolder di PCB bolong 7x9 cm. Layout PCB tampak atas dan bawah ada di [assets/pcb_atas.png](assets/pcb_atas.png) dan [assets/pcb_bawah.png](assets/pcb_bawah.png).

### Pinout

| Fungsi | Pin ESP32-S3 | Fungsi | Pin ESP32-S3 |
|---|---|---|---|
| PWMA (motor kiri) | IO4 | Encoder kiri A / B | IO11 / IO12 |
| AIN2 / AIN1 | IO5 / IO6 | Encoder kanan A / B | IO13 / IO14 |
| STBY | IO7 | MPU6050 SDA / SCL | IO21 / IO47 |
| BIN1 / BIN2 | IO15 / IO16 | Baca tegangan baterai | IO1 |
| PWMB (motor kanan) | IO17 | Push button start/stop | IO2 |

Pin 0, 3, 45, 46 (strapping), 19 sama 20 (USB), dan 26 sampai 37 (dipakai flash + PSRAM) sengaja nggak dipakai.

### Power management

Daya motor sama daya logic dipisah:
- **Jalur motor (VM):** baterai 2S (7.4 sampai 8.4 V) lewat fuse 5A dan saklar langsung ke VM TB6612. Di dekat VM dikasih kapasitor 470uF + 100nF buat nahan lonjakan arus waktu motor start atau ganti arah.
- **Jalur logic:** dari VM yang sama masuk ke buck MP1584 yang di-set 5.0 V. Output 5V ini ke pin 5V ESP32 (lewat dioda 1N5819 biar nggak bentrok sama 5V dari USB pas lagi upload) dan ke VCC MPU6050. 3V3 dari regulator ESP32 dipakai buat VCC logic TB6612 dan encoder.
- Tegangan baterai dibaca lewat pembagi tegangan 100k / 33k ke IO1. Kalau di bawah 6.4 V lebih dari 2 detik, motor otomatis dimatiin biar baterai nggak over discharge (baterainya nggak pakai BMS).

## 5. Implementasi Metode

### Akuisisi data dan filtering

MPU6050 dibaca lewat I2C 400 kHz setiap 5 ms. Setting sensornya: gyro +-500 deg/s, accelerometer +-2g, DLPF internal 42 Hz.

Sudut miring bisa didapat dari dua sumber, dan dua-duanya punya kelemahan:
- **Accelerometer:** `atan2(ay, az)`. Bener kalau robot diam, tapi kena getaran motor jadi noisy banget
- **Gyro:** kecepatan sudut diintegralkan. Hasilnya halus, tapi lama-lama melenceng (drift) karena error kecil ikut ketambah terus

Makanya dipakai **complementary filter**:

```
sudut = 0.98 * (sudut + gyro * dt) + 0.02 * sudut_accel
```

Gyro dipercaya buat perubahan cepat, accelerometer buat koreksi pelan-pelan biar nggak drift. Bias gyro dihitung tiap kali robot dinyalain (rata-rata 400 data waktu robot masih diam).

Kecepatan robot dihitung dari selisih count encoder tiap 5 ms, terus dihaluskan pakai low pass filter sederhana (`v = 0.8 * v + 0.2 * v_baru`).

### Sistem kontrol

Kontrolnya dibuat bertingkat (cascade), semua jalan di task FreeRTOS terpisah dengan periode 5 ms (200 Hz) pakai `vTaskDelayUntil`, jadi timing-nya tetap walaupun WiFi lagi sibuk.

1. **PI kecepatan (loop luar).** Inputnya selisih kecepatan robot dengan kecepatan yang diminta dari HP. Outputnya setpoint sudut.
   `setpoint = -(kv * error_kecepatan + kvi * integral_error_kecepatan)`
   Jadi kalau robot kebablasan maju, setpoint dibikin condong ke belakang biar dia ngerem. Loop ini juga yang bikin robot nggak jalan-jalan sendiri waktu disuruh diam.
2. **PID sudut (loop dalam).** `pwm = kp * error_sudut + ki * integral + kd * gyro`. Suku D pakai gyro langsung, bukan turunan error, biar nggak ada lonjakan waktu setpoint berubah.
3. **Kompensasi deadband.** Motor baru mulai muter kalau PWM di atas nilai tertentu, jadi PWM ditambah sedikit. Tambahannya dibikin naik halus di sekitar 0 (bukan loncat), soalnya kalau loncat robotnya malah getar.
4. **Belok.** PWM kiri dikurangi dan kanan ditambah sebesar `kBelok * (target_belok - gyro_z) + kBelokFF * target_belok`.

Perintah dari HP juga dinaikkan pelan-pelan (maksimal 0.6 m/s per detik) biar robot nggak kaget.

**Proses tuning:** awalnya parameter dicari pakai simulasi, terus di-tuning ulang langsung di robot lewat halaman web (parameter bisa diubah tanpa upload ulang). Tiap perubahan diuji 10 detik, terus data log-nya didownload dan dibandingin (simpangan sudut, drift posisi, sama seberapa getar PWM-nya).
- kd awal 0.7 bikin robot getar di sekitar 13 Hz, jadi kd diturunin ke 0.2 dan kp ke 9
- deadband 3% kebesaran (getar), diturunin ke 1.5%
- Filter di suku D sama loop yang lebih cepat (500 Hz) malah bikin lebih jelek, jadi nggak dipakai

**Parameter akhir:**

| Parameter | Nilai | Keterangan |
|---|---|---|
| kp | 9 | PWM % per derajat |
| ki | 0 | |
| kd | 0.2 | PWM % per (derajat/s) |
| kv | 20 | derajat per (m/s) |
| kvi | 10 | derajat per meter |
| alpha | 0.98 | complementary filter |
| deadband | 1.5 % | |
| frekuensi loop | 200 Hz | |
| setpoint sudut | 0 derajat terhadap titik seimbang | offset (sudutNol) dikalibrasi dari web, hasil terakhir -1.98 derajat |

### Remote control

ESP32 nyambung ke WiFi (hotspot HP) dan jalanin web server. Di HP tinggal buka IP robot, ada tombol MULAI / STOP, joystick buat maju dan belok, grafik sudut, sama tabel parameter. Kalau HP putus (0.5 detik nggak ada perintah), robot otomatis berhenti di tempat.

Selain dari HP, robot juga bisa di-start / stop pakai push button di atas robot.

### Struktur kode

```
src/main.cpp         program utama
src/web.h            halaman web buat remote
src/wifi_config.h    nama + password WiFi (nggak di-upload, contoh di wifi_config.example.h)
test/cek_imu/        cek MPU6050, hitung offset gyro, grafik sudut raw vs filter
test/tes_motor/      cek arah motor, PWM, encoder, sama cari deadband
```

Project pakai PlatformIO. Upload: `pio run -t upload`. Kalau robot udah nyambung WiFi bisa upload tanpa kabel: `pio run -e ota -t upload`.

## 6. Hasil Pengujian dan Data Eksperimen

### Grafik Serial Plotter

Program utama ngirim `sudut_raw`, `sudut_filter`, sama `setpoint` ke Serial Plotter tiap 20 ms.

![Serial Plotter waktu balancing](assets/plotter_balancing.png)

Grafik di atas diambil waktu robot lagi balancing (sumbu Y dalam derajat, sumbu X nomor sampel, 1 sampel = 20 ms):
- **sudut_raw** (merah) itu sudut dari accelerometer aja. Nilainya loncat-loncat sampai sekitar +44 dan -39 derajat, padahal robotnya nggak miring sejauh itu. Ini karena accelerometer ikut kebaca percepatan waktu roda ngegas dan ngerem, ditambah getaran dari motor dan rangka.
- **sudut_filter** (hijau) itu hasil complementary filter (alpha 0.98). Lonjakan dari accelerometer hampir nggak kelihatan lagi, sudutnya tetap halus di kisaran 2 sampai 7 derajat. Ini nunjukin kenapa filter wajib dipakai, kalau PID dikasih sudut_raw langsung motornya bakal ikut loncat-loncat.
- **setpoint** (biru) itu sudut target dari loop kecepatan. Garis hijau selalu nempel sama garis biru, artinya PID sudut bisa ngikutin target dengan baik dan robot nggak berosilasi besar.
- Di bagian akhir grafik lonjakan merahnya hilang dan ketiga garis ketemu, itu waktu robot udah diem stabil di tempat.

Hasil pengukuran waktu robot diam di tempat (log 10 detik):
- Simpangan sudut (standar deviasi) sekitar 0.3 sampai 0.4 derajat
- Robot geser maju mundur sekitar 1 sampai 4 cm dalam 10 detik
- Respon belok: perintah 60 derajat/s, hasil terukur 59 sampai 60 derajat/s

### Pengujian di lintasan

| Percobaan | Jarak tempuh (m) | Waktu (s) | Check point | Status |
|---|---|---|---|---|
| 1 | | | | |
| 2 | | | | |
| 3 | | | | |

## 7. Analisis Kendala dan Evaluasi

| Masalah | Penyebab | Solusi |
|---|---|---|
| Robot tiba-tiba kabur terus nggak berhenti | MPU6050 ke-reset kena noise motor terus masuk sleep. Datanya masih kebaca tapi nilainya sama terus, jadi sudut kelihatan tegak padahal robotnya udah miring | Program ngecek kalau data accel + gyro sama persis 10x berturut-turut, motor langsung dimatiin dan sensor di-init ulang |
| Robot getar terus walaupun berdiri | kd kegedean, ditambah backlash gearbox | kd diturunin, deadband dibikin halus. Sisa getar kecil (3 sampai 12 Hz) dari backlash gearbox nggak bisa diilangin lewat program |
| Deadzone motor | Motor baru muter di PWM tertentu | Kompensasi deadband 1.5% |
| Waktu belok robot kayak mundur dulu | Waktu mulai jalan, robot harus condong dulu, jadi rodanya mundur sedikit (sifat alami inverted pendulum) | Perintah gerak dinaikkan pelan-pelan biar mundurnya kecil |
| MPU6050 kadang nggak kebaca waktu baru nyala | Dapet power dari buck yang telat nyala dibanding ESP32 | Init sensor dicoba ulang sampai 40 kali |
| Robot kelebaran (awalnya 22.5 cm) | Batas lebar 20 cm | Desain chassis dirombak, motor dimundurin ke tengah dan ganti roda 67 mm. Body bawah jadi 130 mm, lebar total sekitar 19.6 cm. Lantai baterai tetap 136 mm karena posisinya di atas roda, jadi nggak nambah lebar |
| Tegangan baterai turun | Baterai tanpa BMS | Tegangan dipantau, motor mati otomatis di bawah 6.4 V |

## 8. Kesimpulan dan Video Demonstrasi

- Robot bisa berdiri sendiri dengan simpangan sudut sekitar 0.3 derajat waktu diam
- Kombinasi complementary filter + PI kecepatan + PID sudut cukup buat bikin robot stabil sekaligus bisa dikontrol maju dan belok dari HP
- Pemakaian task FreeRTOS terpisah bikin loop kontrol tetap 200 Hz walaupun WiFi jalan bareng
- Hal yang paling ngaruh ke kestabilan: posisi baterai (titik berat), nilai kd, sama backlash gearbox

Video demo: (link video)
