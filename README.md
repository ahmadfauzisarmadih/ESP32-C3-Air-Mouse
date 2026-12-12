# ESP32-C3 Air Mouse (`AirMouseCode`) — Dot-PCB + TP4056 + Baterai 14500 + Switch ON/OFF

Air Mouse nirkabel berbasis **Bluetooth Low Energy (BLE HID)** menggunakan **ESP32-C3 Super Mini** dan sensor giroskop **MPU6050**, dirakit pada **Dot-PCB 10×24 (2.54 mm)** dengan sistem daya portabel menggunakan **baterai Li-Ion 14500 (3.7V)**, modul charger **TP4056**, serta **slide switch ON/OFF**.

> [!NOTE]
> **Keterangan Modifikasi / Sumber Asli:**
> Kode pada repository ini merupakan **hasil modifikasi** dari proyek asli **[IYSTREEM/ESP32-Air-Mouse](https://github.com/IYSTREEM/ESP32-Air-Mouse.git)** (`https://github.com/IYSTREEM/ESP32-Air-Mouse.git`).

<p align="center">
  <img src="assets/AirMouse.jpeg" alt="Foto Perakitan ESP32-C3 Air Mouse pada Dot-PCB" width="420" />
</p>

---

## Ringkasan Modifikasi dari Versi Asli

Dibandingkan dengan kode asli dari `IYSTREEM/ESP32-Air-Mouse`, versi (`AirMouseCode.ino`) ini menambahkan dan menyempurnakan fitur berikut:

1. **Tambahan Tombol Keyboard `ESC`**: Mengirimkan HID Keyboard Report (Report ID `2`, keycode `0x29`) saat ditekan.
2. **Tambahan Tombol Toggle/Lock Gyro (`BTN_LOCK`)**: Mengaktifkan atau mengunci (`ON/OFF`) pergerakan kursor MPU6050 tanpa memutus koneksi BLE (default saat boot dalam kondisi **OFF / Locked**).
3. **Pemindahan `BTN_DOWN` ke `GPIO21`**: Scroll bawah dipindah ke `GPIO21` agar `GPIO8` bebas digunakan sebagai LED indikator status BLE.
4. **Indikator Status BLE (`BLE_LED` pada `GPIO8`, Aktif-LOW)**:
   - **Berkedip** (interval `250 ms`): perangkat belum terhubung / menunggu pairing BLE.
   - **Menyala konstan**: terhubung ke komputer/smartphone via BLE.
5. **Skema Dot-PCB Zero-Conflict & Daya Portabel**: Tata letak Dot-PCB 10 kolom (`J → A`) × 24 baris dengan Common GND terpadu (`C15 → H7 → C1`), **TP4056**, **Baterai 14500**, dan **Switch ON/OFF**.

---

## Daftar Komponen (Hardware)

| No | Komponen | Jumlah | Keterangan |
|---|---|---|---|
| 1 | **ESP32-C3 Super Mini** | 1 | Mikrokontroler utama + BLE 5.0 (dipasang baris 7 & 13, kolom `I–B`, USB-C di kiri) |
| 2 | **MPU6050 (GY-521)** | 1 | Sensor Gyroscope I2C `0x68` (dipasang baris 1, kolom `B–I`) |
| 3 | **Push Button Tactile 4-Pin** | 7 | ESC, Klik Kiri, Scroll Up, Scroll Down, Middle, Klik Kanan, ON/OFF Gyro |
| 4 | **Dot-PCB / Perfboard 10×24** | 1 | Grid lubang 2.54 mm, kolom `J–A` × baris `1–24` |
| 5 | **Modul Charger TP4056 (USB-C)** | 1 | Disarankan tipe 6-pin (dengan IC proteksi `DW01A + FS8205A`) |
| 6 | **Baterai Li-Ion 14500 (3.7V)** + Holder | 1 | Tegangan kerja `3.0V–4.2V` (full) |
| 7 | **Slide Switch ON/OFF (SPDT)** | 1 | Memutus/menyambung suplai `OUT+` ke pin `5V` ESP32-C3 (`I7`) |
| 8 | **Dioda Schottky 1N5819 / SS14** *(Opsional)* | 1 | Proteksi tambahan arus balik USB saat flashing |

---

## Visualisasi Skema Wiring (Dot-PCB + Power)

![Skema Wiring Dot-PCB ESP32-C3 Air Mouse dengan TP4056, Baterai 14500, dan Switch ON/OFF](assets/wiring_diagram.svg)

---

## Tabel Skema Wiring Lengkap (Dot-PCB `J1–A24`)

### A. Sistem Daya (TP4056 + Baterai 14500 + Switch ON/OFF)

| Dari | Ke | Keterangan |
|---|---|---|
| Baterai 14500 `(+)` | TP4056 `B+` | Kutub positif baterai Li-Ion 3.7V |
| Baterai 14500 `(-)` | TP4056 `B-` | Kutub negatif baterai Li-Ion 3.7V |
| TP4056 `OUT+` | Pin Tengah (`COM`) Slide Switch | Jalur positif terproteksi (`3.0V–4.2V`) |
| Pin `ON` Slide Switch | ESP32-C3 `I7` (`5V` / VIN) | Masuk ke regulator LDO onboard 3.3V |
| Pin `OFF` Slide Switch | *(Kosong / Tidak terhubung)* | Memutus suplai ke ESP32-C3 saat OFF |
| TP4056 `OUT-` | ESP32-C3 `H7` (`GND`) | Common ground seluruh rangkaian |

> [!CAUTION]
> **Peringatan Keamanan Daya (Penting!):**
> 1. **JANGAN menghubungkan baterai 14500 atau `OUT+` TP4056 langsung ke pin `3.3V` (`G7`) ESP32-C3!** Baterai penuh memiliki tegangan **4.2V**, sedangkan batas maksimum pin `3.3V` ESP32-C3 adalah **3.6V**. Selalu hubungkan ke pin **`5V` (`I7`)** agar diturunkan secara aman oleh regulator LDO onboard menjadi 3.3V.
> 2. **Matikan Slide Switch (`OFF`) sebelum mencolokkan kabel USB-C ke ESP32-C3** (untuk upload kode/Serial Monitor), agar tegangan 5V USB tidak mengalir balik ke `OUT+` TP4056. Alternatifnya, pasang **dioda Schottky (1N5819 / SS14)** antara pin `ON` Switch (anoda) dan pin `5V` ESP32-C3 (`I7`, katoda).
> 3. **Meletakkan Switch di jalur `OUT+`** memungkinkan baterai tetap dapat diisi melalui port USB-C TP4056 saat perangkat dalam posisi **OFF**.
> 4. **Tips umur baterai 14500:** Modul TP4056 standar umumnya memakai resistor `Rprog = 1.2 kΩ` (arus charge `1A`). Untuk baterai 14500 berkapasitas 600–800 mAh, Anda dapat mengganti `Rprog` menjadi `2 kΩ` (~580 mA) atau `3 kΩ` (~400 mA) jika ingin pengisian lebih dingin dan awet.

### B. Sensor MPU6050 (Baris 1, Kolom `B–I`)

| Pin MPU6050 | Lubang Dot-PCB | Koneksi ke ESP32-C3 | Keterangan |
|---|---|---|---|
| `VCC` | `B1` | `G7` (`3.3V`) | Suplai 3.3V teregulasi dari ESP32-C3 |
| `GND` | `C1` | `H7` (`GND`) | Common ground (`C15 → H7 → C1`) |
| `SCL` | `D1` | `E7` (`GPIO3`) | Jalur clock I2C (`400 kHz`) |
| `SDA` | `E1` | `F7` (`GPIO4`) | Jalur data I2C (`400 kHz`) |
| `XDA, XCL, AD0, INT` | `F1–I1` | *(Tidak dipakai)* | Alamat default MPU6050 `0x68` |

### C. Pemetaan 7 Tombol Tactile & Rel Dot-PCB (`J15–A24`)

Semua tombol menggunakan mode internal `INPUT_PULLUP` (sisi sinyal ke pin GPIO, sisi GND terhubung melalui rantai Common GND menuju `C15 → H7`).

| Tombol / Fungsi | Pin ESP32-C3 | Lubang ESP32 | Jalur Kabel ke Rel Sinyal | Rel Sinyal Switch | Rel GND Switch |
|---|---|---|---|---|---|
| **ESC** (`Keyboard ESC`) | `GPIO5` | `I13` | `I13 → J15` | `J15–J18` | `H15–H18` |
| **KIRI** (`Left Click`) | `GPIO6` | `H13` | `H13 → J21` | `J21–J24` | `H21–H24` |
| **UP** (`Scroll Up`) | `GPIO7` | `G13` | `G13 → G15` | `G15–D15` | `G17–D17` |
| **BAWAH** (`Scroll Down`) | `GPIO21` | `B13` | `B13 → D23` *(lewat bawah baris 24)* | `G23–D23` | `G21–D21` |
| **MIDDLE** (`Middle Click` / `BOOT`) | `GPIO9` | `E13` | `E13 → D20` | `D20–G20` | `D18–G18` |
| **KANAN** (`Right Click`) | `GPIO10` | `D13` | `D13 → A21` | `A21–A24` | `C21–C24` |
| **ON/OFF** (`Toggle Gyro Lock`) | `GPIO20` | `C13` | `C13 → A15` | `A15–A18` | `C15–C18` |
| **BLE LED** *(Indikator Onboard)* | `GPIO8` | `F13` | *(LED internal board, aktif-LOW)* | — | — |

### D. Jalur Rantai Common GND (Zero-Conflict)

- **Rantai GND Kiri:** `D17 → D18 → C18 → C21 → D21` *(pastikan `D21 ≠ D24` dan `A18 ≠ C18` tidak tersambung)*
- **Rantai GND Kanan:** `G17 → G18 → H18 → H21 → G21`
- **Jembatan Kiri–Kanan:** `D17 ↔ G17`
- **Jalur Utama Common GND:** `C15 → H7 (ESP32 GND) → C1 (MPU6050 GND)` (+ `TP4056 OUT- → H7`)

> [!IMPORTANT]
> **Catatan Pin Firmware vs Skema Dot-PCB:**
> Pada file [`AirMouseCode/AirMouseCode.ino`](AirMouseCode/AirMouseCode.ino) saat ini, definisi pin di bagian `// === Pin Configuration ===` masih menggunakan urutan swap lama (`BTN_ESC = 6`, `BTN_LEFT = 5`, `BTN_RIGHT = 20`, `BTN_LOCK = 10`, `BTN_DOWN = 21`, `BTN_UP = 7`, `BTN_MIDDLE = 9`, `BLE_LED = 8`). Jika Anda menyolder mengikuti tata letak Dot-PCB pada gambar di atas (`ESC=5`, `KIRI=6`, `UP=7`, `BAWAH=21`, `MIDDLE=9`, `KANAN=10`, `ON/OFF=20`), silakan sesuaikan konstanta `BTN_*` di [`AirMouseCode/AirMouseCode.ino`](AirMouseCode/AirMouseCode.ino) sebelum upload.

---

## Struktur Repository

```text
.
├── .gitignore
├── README.md
├── AirMouseCode/
│   └── AirMouseCode.ino        # Sketch Arduino utama untuk ESP32-C3 Super Mini
└── assets/
    ├── AirMouse.jpeg           # Foto hasil perakitan perangkat pada Dot-PCB
    └── wiring_diagram.svg      # Visualisasi lengkap skema Dot-PCB + TP4056 + 14500 + Switch
```

---

## Cara Instalasi & Upload Firmware

1. **Siapkan Arduino IDE**:
   - Install board package **esp32 by Espressif Systems** melalui *Boards Manager*.
   - Pilih board: **ESP32C3 Dev Module** (aktifkan *USB CDC On Boot: Enabled* jika ingin melihat log pada Serial Monitor via USB-C).
2. **Install Library**:
   - Buka *Library Manager* di Arduino IDE, lalu install **[NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino)** oleh `h2zero`.
   - Library `Wire` dan `Preferences` sudah bawaan dari package ESP32.
3. **Pastikan Switch Daya OFF**:
   - Matikan Slide Switch ON/OFF baterai sebelum menghubungkan ESP32-C3 ke PC melalui kabel USB-C.
4. **Upload Sketch**:
   - Buka file [`AirMouseCode/AirMouseCode.ino`](AirMouseCode/AirMouseCode.ino) di Arduino IDE.
   - Klik **Upload**.
   - Buka **Serial Monitor** di baud rate `115200` untuk memantau inisialisasi MPU6050, kalibrasi, dan status BLE.

---

## Cara Penggunaan & Kalibrasi

1. **Nyalakan Perangkat**: Geser **Slide Switch ON/OFF** ke posisi **ON**. LED biru (`GPIO8`) akan berkedip (`250 ms`) menandakan mode pairing BLE aktif.
2. **Pairing Bluetooth**: Cari perangkat bernama **`ESP32 Air Mouse`** di pengaturan Bluetooth laptop/PC/smartphone Anda, lalu hubungkan. Saat terhubung, LED pada `GPIO8` akan menyala konstan.
3. **Mengaktifkan Gerakan Kursor**: Secara default setelah menyala, gerakan MPU6050 dalam kondisi **OFF (Locked)** agar kursor tidak bergerak liar. Tekan tombol **ON/OFF Gyro (`BTN_LOCK`)** satu kali untuk mengaktifkan (`ON`), dan tekan lagi untuk mengunci (`OFF`).
4. **Kalibrasi Ulang Gyro**:
   - Pada boot pertama, letakkan perangkat diam di permukaan datar selama proses kalibrasi (`250` sampel); hasil kalibrasi disimpan otomatis ke memori NVS (`Preferences` namespace `"airmouse"`).
   - Jika suatu saat kursor mengalami *drift* (bergeser sendiri), **tahan tombol Tengah (`BTN_MIDDLE` / `GPIO9`) saat menyalakan perangkat** sampai proses kalibrasi ulang dimulai, lalu diamkan perangkat selama beberapa detik.
5. **Pengaturan Sensitivitas** (opsional di dalam `AirMouseCode.ino`):
   - `horizontalDivisor = 8.0f` dan `verticalDivisor = 5.0f` (semakin kecil angka, semakin sensitif).
   - `gyroDeadzone = 0.8f`, `smoothFactor = 0.25f`, `invertX = false`, `invertY = false`.

---

## Troubleshooting

- **`MPU6050 not found. Check wiring (SDA=GPIO4, SCL=GPIO3)` di Serial Monitor**: Periksa ulang jalur `SDA` (`F7 → E1`), `SCL` (`E7 → D1`), `VCC` (`G7 → B1`), dan pastikan Common GND (`C15 → H7 → C1`) tersambung baik.
- **ESP32-C3 tidak boot / masuk mode download terus saat dinyalakan**: Pastikan tombol Tengah (`GPIO9` / `E13`, pin `BOOT`) tidak tertekan atau korslet ke `GND` saat perangkat baru dinyalakan.
- **Perangkat tidak mau menyala dengan baterai 14500**: Pastikan tegangan baterai > 3.2V dan colokkan charger USB-C ke modul TP4056 sebentar untuk membangunkan IC proteksi (`DW01A`) setelah pemasangan baterai baru.

---

## Kredit

- **Proyek Asli**: [IYSTREEM/ESP32-Air-Mouse](https://github.com/IYSTREEM/ESP32-Air-Mouse.git)
- **Modifikasi**: Penambahan tombol `ESC`, tombol toggle lock gyro (`BTN_LOCK`), pemindahan `BTN_DOWN` ke `GPIO21`, indikator LED status BLE (`GPIO8`), serta skema Dot-PCB lengkap dengan TP4056 + Baterai 14500 + Switch ON/OFF.
