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


| No | Komponen | Jumlah | Harga satuan | Subtotal | Sumber harga |
|---|---|---:|---:|---:|---|
| 1 | ESP32-S3 (YD-ESP32-S3 N16R8) | 1 | Rp 130.000 | Rp 130.000 | [Shopee](https://shopee.co.id/Development-Board-YD-ESP32-S3-DevKitC-N16R8-DevKit-PSRAM-AIOT-AI-IOT-i.29614947.21695272223?extraParams=%7B%7D) |
| 2 | MPU6050 (modul GY-521) | 1 | Rp 38.000 | Rp 38.000 | [Ichibot Store](https://store.ichibot.id/product/gy-521-mpu-6050-3-axis-gyroscope-accelerometer-sensor/) |
| 3 | Modul driver motor TB6612FNG | 1 | Rp 33.050 | Rp 33.050 | [Shopee](https://shopee.co.id/TB6612FNG-Dual-DC-Motor-Driver-1A-Module-i.272713392.7539812215) |
| 4 | Motor JGA25-370 12 V 620 rpm + encoder | 2 | Rp 129.800 | Rp 259.600 | [CNC Store Bandung](https://cncstorebandung.com/product/motor-dc-jga25-370-12v-gearbox-torsi-besar-disc-encoder-untuk-robot-otomatisasi/)|
| 5 | Roda 67 mm | 2 | Rp 27.500 | Rp 55.000 | [CNC Store Bandung](https://cncstorebandung.com/product/roda-robot-smart-car-67mm-12-rim-red-rc-whell-velg-ban-karet-radial/) |
| 6 | Coupling kuningan 4 mm | 2 | Rp 14.625 | Rp 29.250 | [Ichibot Store](https://store.ichibot.id/product/hub-coupling-motor-dc-dengan-roda-shaft-4mm/)|
| 7 | Baterai 18650 | 2 | Rp 17.000 | Rp 34.000 | [CNC Store Bandung](https://cncstorebandung.com/product/baterai-batre-battery-18650-rill-1500-mah/) |
| 8 | Holder baterai 18650 2 slot seri | 1 | Rp 10.000 | Rp 10.000 | [Makassar Robotika](https://makassarrobotika.com/produk-detail/PW002?produk=Holder-Baterai%2FKotak-Baterai-18650-2-Slot-Seri-Kabel) |
| 9 | Buck converter MP1584 | 1 | Rp 7.500 | Rp 7.500 | [CNC Store Bandung](https://cncstorebandung.com/product/mp1584-small-adjustable-step-down-dc-3a-4-5-28v-to-0-8-20v-module/) |
| 10 | Saklar KCD1 | 1 | Rp 3.000 | Rp 3.000 | [Beetrona](https://tokobeetrona.com/produk/saklar-switch-on-off-2-pin-6a-250v-kcd1-101/) |
| 11 | Fuse 5 A | 1 | Rp 700 | Rp 700 | [Digiware Store](https://digiwarestore.com/id/fuse/fuse-5a-besar-261004.html) |
| 12 | Push button momentary 16 mm | 1 | Rp 2.500 | Rp 2.500 | [Ichibot Store](https://store.ichibot.id/product/push-button-r13-507-self-reset-16mm-hijau/) |
| 13 | PCB bolong 7 × 9 cm | 1 | Rp 10.000 | Rp 10.000 | [Shopee](https://shopee.co.id/PCB-Dot-Matrix-lubang-7x9-cm-Double-Layer-Through-Hole-7x9cm-FR4-Protoboard-i.40516133.15138045652) |
| 14 | Female header 1×40, 2,54 mm | 2 strip | Rp 1.500 | Rp 3.000 | [Jogjarobotika](https://www.jogjarobotika.com/produk/580/1x40-pin-female-header-single-row-254-mm) |
| 15 | Resistor 100 kΩ | 1 | Rp 50 | Rp 50 | [Jogjarobotika](https://www.jogjarobotika.com/index.php/produk/499/100k-ohm-14watt-carbon-film-resistor) |
| 16 | Resistor 33 kΩ | 1 | Rp 50 | Rp 50 | [Jogjarobotika](https://www.jogjarobotika.com/index.php/produk/491/33k-ohm-14watt-carbon-film-resistor) |
| 17 | Kapasitor 470 µF | 1 | Rp 1.000 | Rp 1.000 | [Jogjarobotika](https://www.jogjarobotika.com/kategori/114/elco) |
| 18 | Kapasitor 100 nF | 1 | Rp 200 | Rp 200 | [Ichibot Store](https://store.ichibot.id/product/capacitor-ceramic-kapasitor-keramik-100nf-0-1uf-100000pf-50v-104/) |
| 19 | Dioda 1N5819 | 1 | Rp 300 | Rp 300 | [Jogjarobotika](https://www.jogjarobotika.com/produk/1422/1n5819-rectifier-diode) |
| 20 | Spacer kuningan M3 30 mm | 8 | Rp 2.910 | Rp 23.280 | [Ichibot Store](https://store.ichibot.id/product/30mm-spacer-besi-m3-kuningan-panjang-30-6-mm/) |
| 21 | Spacer kuningan M3 25 mm | 4 | Rp 700 | Rp 2.800 | [Shopee](https://shopee.co.id/25mm-Spacer-Besi-M3-Kuningan-Panjang-25--6-mm-i.76522437.25606468863) |
| 22 | Spacer nylon M3 10 mm | 4 | Rp 1.200 | Rp 4.800 | [Jogjarobotika](https://jogjarobotika.com/index.php/produk/1536/spacer-nylon-m310mm) |
| 23 | Baut M3 | 16 | Rp 100 | Rp 1.600 | [Jogjarobotika](https://www.jogjarobotika.com/produk/1803/baut-m3x6mm-flat-head) |
| 24 | Kabel serabut AWG 22 | 1 m | Rp 3.000/m | Rp 3.000 | [CNC Store Bandung](https://cncstorebandung.com/product/kabel-serabut-awg-22-awg22-high-quality-merah-permeter/) |
| 25 | Cetak chassis PLA (3 bagian) | 94 g | Rp 1.000/g | Rp 94.000 | [Execute 3D](https://execute3d.com/#harga) |
| | **Total estimasi** | | | **Rp 746.680** | |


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

### Pengujian performa robot

Dalam uji coba mandiri, robot berhasil berdiri tanpa penyangga serta menjaga keseimbangan saat maju dan belok dengan kendali dari HP.

| Skenario uji | Hasil | Catatan uji coba mandiri |
|---|---|---|
| Berdiri tanpa penyangga | Berhasil menjaga keseimbangan | Selama 10 detik, standar deviasi sudut sekitar 0,3–0,4° dan robot bergeser maju-mundur sekitar 1–4 cm. |
| Bergerak maju dengan kendali HP | Berhasil maju sambil menjaga keseimbangan | Robot sempat bergerak sedikit ke belakang saat mulai maju untuk menyesuaikan kemiringannya. |
| Belok dengan kendali HP | Berhasil belok sambil menjaga keseimbangan | Pada perintah belok 60°/s, laju putar yang terukur sekitar 59–60°/s. |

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

### Video demonstrasi

https://github.com/user-attachments/assets/1cbdfbbc-a1f6-4f24-86a2-480fb9a59b63

https://github.com/user-attachments/assets/4b594928-c387-4c6f-8764-97a347540609
