# ESP32-C3 Air Mouse (Modifikasi Tombol ESC & Lock Gyro + Daya 14500)

Air Mouse nirkabel berbasis **Bluetooth Low Energy (BLE HID)** menggunakan **ESP32-C3 Super Mini** dan sensor giroskop **MPU6050**, dilengkapi sistem daya portabel menggunakan **baterai Li-Ion 14500 (3.7V)**, modul charger **TP4056**, serta **switch ON/OFF**.

> [!NOTE]
> **Keterangan Modifikasi / Sumber Asli:**
> Kode pada repository ini merupakan **hasil modifikasi** dari proyek asli **[IYSTREEM/ESP32-Air-Mouse](https://github.com/IYSTREEM/ESP32-Air-Mouse.git)** (`https://github.com/IYSTREEM/ESP32-Air-Mouse.git`).

---

## Ringkasan Modifikasi dari Versi Asli

Dibandingkan dengan kode asli dari `IYSTREEM/ESP32-Air-Mouse`, versi (`CodeESC.ino`) ini menambahkan dan mengubah beberapa fitur serta pemetaan pin:

1. **Tambahan Tombol Keyboard `ESC` (`BTN_ESC` pada `GPIO6`)**: Mengirimkan HID Keyboard Report (Report ID `2`, keycode `0x29`) saat ditekan.
2. **Tambahan Tombol Toggle/Lock Gyro (`BTN_LOCK` pada `GPIO10`)**: Mengaktifkan atau mengunci (`ON/OFF`) pergerakan kursor MPU6050 tanpa memutus koneksi BLE (default saat boot dalam kondisi **OFF / Locked**).
3. **Penyesuaian Pemetaan Pin (Pin Swap)**:
   - `BTN_ESC` (`GPIO6`) ditukar posisinya dengan `BTN_LEFT` (`GPIO5`).
   - `BTN_LOCK` (`GPIO10`) ditukar posisinya dengan `BTN_RIGHT` (`GPIO20`).
   - `BTN_DOWN` dipindah dari `GPIO8` ke `GPIO21` agar `GPIO8` bebas untuk LED indikator BLE.
   - `BTN_MIDDLE` dipindah ke `GPIO9` (sekaligus berfungsi sebagai pemicu kalibrasi ulang jika ditahan saat boot).
4. **Indikator Status BLE (`BLE_LED` pada `GPIO8`, Aktif-LOW)**:
   - **Berkedip** (interval `250 ms`): perangkat belum terhubung / menunggu pairing BLE.
   - **Menyala konstan**: terhubung ke komputer/smartphone via BLE.
5. **Sistem Daya Portabel**: Penambahan skema **TP4056 + Baterai 14500 + Switch ON/OFF**.

---

## Daftar Komponen (Hardware)

| No | Komponen | Jumlah | Keterangan |
|---|---|---|---|
| 1 | **ESP32-C3 Super Mini** | 1 | Mikrokontroler utama + BLE 5.0 |
| 2 | **MPU6050 (GY-521)** | 1 | Sensor Gyroscope I2C (`0x68`) |
| 3 | **Push Button (Momentary)** | 7 | Klik Kiri, Klik Kanan, Klik Tengah, Scroll Up, Scroll Down, ESC, Lock Gyro |
| 4 | **Modul Charger TP4056** | 1 | Disarankan tipe 6-pin (dengan IC proteksi DW01A + USB-C) |
| 5 | **Baterai Li-Ion 14500 (3.7V)** + Holder | 1 | Tegangan kerja 3.0V–4.2V (full) |
| 6 | **Switch ON/OFF (Slide / SPST)** | 1 | Memutus/menyambung suplai `OUT+` ke ESP32-C3 |
| 7 | **Dioda Schottky 1N5819 / SS14** *(Opsional)* | 1 | Proteksi tambahan arus balik USB saat flashing |

---

## Visualisasi Skema Wiring

### 1. Diagram Visual (SVG)

![Skema Wiring ESP32-C3 Air Mouse dengan TP4056, Baterai 14500, dan Switch ON/OFF](assets/wiring_diagram.svg)

### 2. Diagram Alur Koneksi (Mermaid)

```mermaid
flowchart LR
    subgraph PWR["Sistem Daya Portabel"]
        BAT["Baterai 14500\n(3.7V Li-Ion)"] -->|"(+) Merah"| BPLUS["TP4056 B+"]
        BAT -->|"(-) Hitam"| BMIN["TP4056 B-"]
        OUTPLUS["TP4056 OUT+"] -->|"3.7V - 4.2V"| SW["Switch ON/OFF"]
        OUTMIN["TP4056 OUT-"] -->|"GND"| GND_RAIL["Common GND"]
    end

    subgraph MCU["ESP32-C3 Super Mini"]
        PIN5V["Pin 5V (VIN)"]
        PINGND["Pin GND"]
        PIN3V3["Pin 3V3 (Regulated)"]
        SDA["GPIO4 (SDA)"]
        SCL["GPIO3 (SCL)"]
        LED["GPIO8 (LED BLE Onboard)"]
        GPIOS["GPIO5, 6, 7, 21, 9, 20, 10"]
    end

    SW -->|"3.7V - 4.2V"| PIN5V
    GND_RAIL --> PINGND

    subgraph SENS["Sensor Gyroscope"]
        MPU["MPU6050 (0x68)"]
    end

    PIN3V3 -->|"3.3V"| MPU
    GND_RAIL -->|"GND"| MPU
    MPU <-->|"SDA"| SDA
    MPU <-->|"SCL"| SCL

    subgraph BTNS["7x Push Button (Active-LOW)"]
        B1["GPIO5: Klik Kiri"]
        B2["GPIO6: ESC"]
        B3["GPIO7: Scroll Atas"]
        B4["GPIO21: Scroll Bawah"]
        B5["GPIO9: Klik Tengah / Recal"]
        B6["GPIO20: Klik Kanan"]
        B7["GPIO10: Toggle Gyro ON/OFF"]
    end

    GPIOS --- BTNS
    BTNS -->|"Saat ditekan"| GND_RAIL
```

### 3. Diagram ASCII (Referensi Cepat)

```text
  [Baterai 14500 3.7V]         [Modul TP4056]           [Switch ON/OFF]
   (+) --------------------> B+             OUT+ -------> [ O---/ ---O ] -------> ESP32-C3 [5V]
   (-) --------------------> B-             OUT- -----------------------------> ESP32-C3 [GND]
                                                                                     |
                                        +--------------------------------------------+
                                        | (Common GND)
                                        v
  [MPU6050]                        [ESP32-C3 Super Mini]                 [7x Push Button] -> [GND]
   VCC  <------------------------  3V3 (3.3V Regulated)     GPIO5  <---- BTN_LEFT   (Klik Kiri)
   GND  <------------------------  GND                      GPIO6  <---- BTN_ESC    (Keyboard ESC)
   SDA  <------------------------  GPIO4                    GPIO7  <---- BTN_UP     (Scroll Atas)
   SCL  <------------------------  GPIO3                    GPIO21 <---- BTN_DOWN   (Scroll Bawah)
                                                            GPIO9  <---- BTN_MIDDLE (Klik Tengah/Boot)
   LED BLE Onboard (Aktif-LOW):    GPIO8                    GPIO20 <---- BTN_RIGHT  (Klik Kanan)
                                                            GPIO10 <---- BTN_LOCK   (Toggle Gyro ON/OFF)
```

---

## Tabel Skema Wiring Lengkap

### A. Sistem Daya (TP4056 + Baterai 14500 + Switch ON/OFF)

| Dari | Ke | Keterangan |
|---|---|---|
| Baterai 14500 `(+)` | TP4056 `B+` | Kutub positif baterai Li-Ion 3.7V |
| Baterai 14500 `(-)` | TP4056 `B-` | Kutub negatif baterai Li-Ion 3.7V |
| TP4056 `OUT+` | Kaki 1 `Switch ON/OFF` | Jalur positif terproteksi (3.0V–4.2V) |
| Kaki 2 `Switch ON/OFF` | ESP32-C3 `5V` (VIN/VBUS) | Masuk ke regulator LDO onboard 3.3V |
| TP4056 `OUT-` | ESP32-C3 `GND` | Common ground seluruh rangkaian |

> [!CAUTION]
> **Peringatan Keamanan Daya (Penting!):**
> 1. **JANGAN menghubungkan baterai 14500 atau `OUT+` TP4056 langsung ke pin `3V3` ESP32-C3!** Baterai penuh memiliki tegangan **4.2V**, sedangkan batas maksimum pin `3V3` ESP32-C3 adalah **3.6V**. Selalu hubungkan ke pin **`5V`** agar diturunkan secara aman oleh regulator LDO onboard menjadi 3.3V.
> 2. **Matikan Switch ON/OFF sebelum mencolokkan kabel USB-C ke ESP32-C3** (untuk upload kode/Serial Monitor), agar tegangan 5V USB tidak mengalir balik ke `OUT+` TP4056. Alternatifnya, pasang **dioda Schottky (1N5819 / SS14)** antara output Switch (anoda) dan pin `5V` ESP32-C3 (katoda).
> 3. **Meletakkan Switch di jalur `OUT+`** (bukan di `B+`) memungkinkan baterai tetap dapat diisi melalui port USB TP4056 saat perangkat dalam posisi **OFF**.
> 4. **Tips umur baterai 14500:** Modul TP4056 standar umumnya memakai resistor `Rprog = 1.2 kΩ` (arus charge `1A`). Untuk baterai 14500 berkapasitas 600–800 mAh, Anda dapat mengganti `Rprog` menjadi `2 kΩ` (~580 mA) atau `3 kΩ` (~400 mA) jika ingin pengisian lebih dingin dan awet.

### B. Sensor MPU6050 (I2C)

| Pin MPU6050 | Pin ESP32-C3 Super Mini | Keterangan |
|---|---|---|
| `VCC` | `3V3` | Suplai 3.3V teregulasi dari ESP32-C3 |
| `GND` | `GND` | Common ground |
| `SDA` | `GPIO4` | Jalur data I2C (`400 kHz`) |
| `SCL` | `GPIO3` | Jalur clock I2C (`400 kHz`) |

### C. Tombol Kontrol & Indikator LED

Semua tombol menggunakan mode internal `INPUT_PULLUP` (satu kaki ke pin GPIO, kaki lainnya ke **GND**).

| Konstanta di Kode | Pin ESP32-C3 | Fungsi | Keterangan |
|---|---|---|---|
| `BTN_LEFT` | `GPIO5` | Klik Kiri Mouse | Tekan ke GND |
| `BTN_ESC` | `GPIO6` | Tombol Keyboard `ESC` | Mengirim keycode `0x29` |
| `BTN_UP` | `GPIO7` | Scroll Atas | Repeat setiap `80 ms` saat ditahan |
| `BTN_DOWN` | `GPIO21` | Scroll Bawah | Repeat setiap `80 ms` saat ditahan |
| `BTN_MIDDLE` | `GPIO9` | Klik Tengah / Recalibrate | **Pin BOOT**: jangan ditekan saat menyalakan alat kecuali ingin kalibrasi ulang gyro |
| `BTN_RIGHT` | `GPIO20` | Klik Kanan Mouse | Tekan ke GND |
| `BTN_LOCK` | `GPIO10` | Toggle Gyro ON/OFF | Menyalakan/mengunci gerakan kursor MPU6050 |
| `BLE_LED` | `GPIO8` | Indikator Status BLE | LED onboard (aktif-LOW): kedip = mencari koneksi, nyala = terhubung |

---

## Struktur Repository

```text
.
├── .gitignore
├── README.md
├── assets/
│   └── wiring_diagram.svg      # Visualisasi skema wiring lengkap
└── CodeESC/
    └── CodeESC.ino             # Sketch Arduino utama untuk ESP32-C3 Super Mini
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
   - Matikan Switch ON/OFF baterai sebelum menghubungkan ESP32-C3 ke PC melalui kabel USB-C.
4. **Upload Sketch**:
   - Buka file [`CodeESC/CodeESC.ino`](CodeESC/CodeESC.ino) di Arduino IDE.
   - Klik **Upload**.
   - Buka **Serial Monitor** di baud rate `115200` untuk memantau inisialisasi MPU6050, kalibrasi, dan status BLE.

---

## Cara Penggunaan & Kalibrasi

1. **Nyalakan Perangkat**: Geser **Switch ON/OFF** ke posisi **ON**. LED biru (`GPIO8`) akan berkedip (`250 ms`) menandakan mode pairing BLE aktif.
2. **Pairing Bluetooth**: Cari perangkat bernama **`ESP32 Air Mouse`** di pengaturan Bluetooth laptop/PC/smartphone Anda, lalu hubungkan. Saat terhubung, LED pada `GPIO8` akan menyala konstan.
3. **Mengaktifkan Gerakan Kursor**: Secara default setelah menyala, gerakan MPU6050 dalam kondisi **OFF (Locked)** agar kursor tidak bergerak liar. Tekan tombol **Lock (`GPIO10`)** satu kali untuk mengaktifkan (`ON`), dan tekan lagi untuk mengunci (`OFF`).
4. **Kalibrasi Ulang Gyro**:
   - Pada boot pertama, letakkan perangkat diam di permukaan datar selama proses kalibrasi (`250` sampel); hasil kalibrasi disimpan otomatis ke memori NVS (`Preferences` namespace `"airmouse"`).
   - Jika suatu saat kursor mengalami *drift* (bergeser sendiri), **tahan tombol Tengah (`GPIO9`) saat menyalakan perangkat** sampai proses kalibrasi ulang dimulai, lalu diamkan perangkat selama beberapa detik.
5. **Pengaturan Sensitivitas** (opsional di dalam `CodeESC.ino`):
   - `horizontalDivisor = 8.0f` dan `verticalDivisor = 5.0f` (semakin kecil angka, semakin sensitif).
   - `gyroDeadzone = 0.8f`, `smoothFactor = 0.25f`, `invertX = false`, `invertY = false`.

---

## Troubleshooting

- **`MPU6050 not found. Check wiring (SDA=GPIO4, SCL=GPIO3)` di Serial Monitor**: Periksa ulang kabel `SDA` (`GPIO4`), `SCL` (`GPIO3`), `VCC` ke `3V3`, dan pastikan `GND` terhubung bersama.
- **ESP32-C3 tidak boot / masuk mode download terus saat dinyalakan**: Pastikan tombol Tengah (`GPIO9` / `BOOT`) tidak tertekan atau korslet ke `GND` saat perangkat baru dinyalakan.
- **Perangkat tidak mau menyala dengan baterai**: Pastikan baterai 14500 terisi (> 3.2V) dan coba colokkan charger USB-C ke modul TP4056 sebentar untuk membangunkan IC proteksi (`DW01A`) setelah pemasangan baterai baru.

---

## Kredit & Lisensi

- **Proyek Asli**: [IYSTREEM/ESP32-Air-Mouse](https://github.com/IYSTREEM/ESP32-Air-Mouse.git)
- **Modifikasi**: Penambahan tombol `ESC`, pemetaan ulang pin, fitur toggle lock gyro (`BTN_LOCK`), indikator LED status BLE (`GPIO8`), serta dokumentasi skema daya TP4056 + Baterai 14500 + Switch ON/OFF.
