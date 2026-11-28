# Deskmate
_**Deskmate**_ adalah teman belajar berbasis ESP32 dan FreeRTOS yang membantu mahasiswa dan pelajar menjaga fokus dengan teknik Pomodoro. Perangkat mendeteksi keberadaan pengguna di meja belajar menggunakan sensor LD2410C. Saat pengguna beranjak dari meja, sesi fokus dijeda otomatis. Timer Pomodoro (25 menit belajar, 5 menit istirahat, dan 15 menit istirahat panjang setelah 4 sesi) ditampilkan di layar OLED bersama status Deskmate lain dalam satu room belajar. Setiap Deskmate memiliki nama yang tersimpan permanen. Beberapa Deskmate dapat bergabung dalam satu room melalui mesh tanpa router. Data belajar dikirim lewat MQTT ke Node-RED untuk analitik dan ditampilkan di dashboard. Saat pengguna tidak terdeteksi selama 5 menit, perangkat masuk mode light sleep untuk menghemat daya.
## Modul yang diimplementasikan
- Multiprocessing (dual-core)
- Task management
- Memory management dan queue
- Deadlock dan sinkronisasi
- Software timer
- MQTT, HTTP, dan Wi-Fi
- Power management
- Node-RED (dashboard dan analitik)
- Mesh
## Fitur
- Deteksi kehadiran dengan sensor LD2410C dan debouncing.
- Timer Pomodoro otomatis: 25 menit fokus, 5 menit istirahat pendek, dan 15 menit istirahat panjang setelah 4 sesi fokus.
- Jeda otomatis saat pengguna tidak terdeteksi selama 60 detik. Timer lanjut otomatis saat pengguna kembali.
- Jeda manual dengan tombol. Jeda manual tidak lanjut otomatis.
- Layar OLED menampilkan timer dan status diri sendiri serta Deskmate lain dalam room yang sama.
- Nama disimpan di NVS, ditambah 4 karakter terakhir MAC address, misalnya `Budi#A3F1`.
- Room sebagai kelompok belajar. Pindah room dilakukan dengan tombol fisik.
- Mesh tanpa router. Hanya root yang terhubung ke hotspot atau router untuk MQTT.
- Event belajar dikirim ke MQTT dan ditampilkan di dashboard Node-RED.
- Kendali jarak jauh dari dashboard: mulai, jeda, lanjut, reset, dan ganti room.
- Mode hemat daya dengan light sleep saat pengguna tidak hadir selama 5 menit.
## Arsitektur
### Sumber kontrol
Tombol fisik dan perintah dari dashboard masuk ke queue yang sama, yaitu `qCmd`. Dengan begitu `pomodoroTask` tetap menjadi satu-satunya pemilik state.
### Task FreeRTOS

|Task|Core|Prioritas|Pemicu|Fungsi|
|---|---|---|---|---|
|`buttonTask`|1|6|Semaphore dari ISR|Debouncing, tekan singkat dan tekan lama|
|`pomodoroTask`|1|5|`qSensor`, `qCmd`, `tickTimer`|Menjalankan FSM dan statistik|
|`sensorTask`|1|4|Periode 500 ms|Membaca UART LD2410C dan debouncing|
|`outputTask`|1|3|`qUi`|OLED dan buzzer|
|`meshTask`|0|2|`qMeshOut`, `mesh.update()`|Mesh; satu-satunya task yang memanggil API mesh|
|`mqttTask`|0|2|Root saja|Client MQTT, publish, dan subscribe|
### Software timer

|Timer|Periode|Tipe|Fungsi|
|---|---|---|---|
|`tickTimer`|1 detik|Auto-reload|Hitung mundur sesi|
|`absentTimer`|60 detik|One-shot, direset saat hadir|Jeda otomatis|
|`heartbeatTimer`|5 detik|Periodik|Mengirim heartbeat mesh|
|`sweepTimer`|1 detik|Periodik|Menandai Deskmate offline setelah 15 detik tanpa heartbeat|

Callback timer hanya mengirim event ke queue dan never blocks.
### Sinkronisasi
- Queue: `qSensor`, `qCmd`, `qUi`, `qMeshOut`, `qMqttOut` (struct buffer)
- `peersMutex` melindungi tabel Deskmate lain.
- `statsMutex` melindungi statistik harian.
- Satu task hanya memegang satu mutex pada satu waktu.
### Mesin status Pomodoro

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> FOCUS : tombol 1 mulai
    FOCUS --> SHORT_BREAK : sesi selesai, bukan kelipatan 4
    FOCUS --> LONG_BREAK : sesi selesai, kelipatan 4
    SHORT_BREAK --> FOCUS : istirahat selesai
    LONG_BREAK --> FOCUS : istirahat selesai
    FOCUS --> PAUSED_MANUAL : tombol 1 jeda
    PAUSED_MANUAL --> FOCUS : tombol 1 lanjut
    FOCUS --> PAUSED_ABSENT : tidak hadir 60 detik
    PAUSED_ABSENT --> FOCUS : hadir kembali
    FOCUS --> IDLE : tombol 2 reset
    SHORT_BREAK --> IDLE : tombol 2 reset
    LONG_BREAK --> IDLE : tombol 2 reset
    PAUSED_MANUAL --> IDLE : tombol 2 reset
    PAUSED_ABSENT --> IDLE : tombol 2 reset
```

Keterangan:
- **IDLE:** belum ada sesi berjalan. Perangkat menunggu tombol 1.
- **FOCUS:** timer 25 menit berjalan. Jeda otomatis hanya berlaku di state ini.
- **SHORT_BREAK:** istirahat 5 menit. Tidak ada jeda otomatis.
- **LONG_BREAK:** istirahat 15 menit setelah setiap 4 sesi fokus.
- **PAUSED_ABSENT:** dijeda otomatis karena tidak hadir. Lanjut otomatis saat pengguna kembali.
- **PAUSED_MANUAL:** dijeda dengan tombol 1. Lanjut hanya dengan tombol 1.
- Buzzer berbunyi saat sesi fokus selesai dan saat istirahat selesai.
- Sensor dipakai saat FOCUS dan PAUSED_ABSENT. Di state lain, pembacaan sensor tidak dipakai untuk jeda otomatis.
## Jaringan
### Mesh
Semua Deskmate terhubung lewat painlessMesh dengan `MESH_PREFIX` dan `MESH_PASSWORD` yang sama. Heartbeat dan event dikirim dengan broadcast. Perintah dikirim langsung ke node tujuan.
### MQTT
Hanya root yang terhubung ke broker. Root meneruskan heartbeat dan event dari mesh ke MQTT, lalu meneruskan perintah dari MQTT ke mesh. `<id>` adalah ID node mesh.

|Topic|Arah|Isi|
|---|---|---|
|`deskmate/<room>/<id>/status`|Root ke broker (retained)|Fase, sisa waktu, kehadiran|
|`deskmate/<room>/<id>/event`|Root ke broker|`pomodoro_done`, `paused`, `resumed`, `absent`|
|`deskmate/<room>/<id>/cmd`|Node-RED ke broker, lalu root ke mesh|`start`, `pause`, `resume`, `reset`, `set_room`|

Last Will hanya dipasang oleh root, karena hanya root yang menjadi client MQTT. Status offline Deskmate lain dikirim oleh root berdasarkan `sweepTimer`.
### Dashboard
Node-RED membaca event dan status, menyimpan data, menampilkan grafik, dan mengirim notifikasi Telegram saat pomodoro selesai atau Deskmate offline.
## Komponen fisik per Deskmate
- ESP32 DevKit V1 (ESP32-WROOM-32)
- Sensor LD2410C
- OLED 0,96″ 128×64 I2C (SSD1306)
- Buzzer aktif 5 V
- Tiga tombol:
    - **Tombol 1:** mulai, jeda, atau lanjut. Tekan singkat.
    - **Tombol 2:** reset. Tekan lama 2 detik.
    - **Tombol 3:** ganti room. Tekan singkat untuk memilih room (pratinjau di OLED), lalu tekan lama 2 detik untuk konfirmasi. Hanya bisa dilakukan saat IDLE atau PAUSED.
- Sumber daya (tambahan jika sempat): power bank 5 V, atau sel 18650 dengan TP4056 (dengan proteksi) dengan MT3608 yang diatur ke 5,0 V.
## Peran ESP32

|Bagian|Deskmate|Root|
|---|---|---|
|Sensor, FSM, OLED, buzzer, tombol|Ya|Ya|
|Mesh|Ya|Ya, dengan `setRoot(true)`|
|Wi-Fi ke hotspot atau router|Tidak|Ya|
|Client MQTT dan `mqttTask`|Tidak|Ya|
Kode firmware sama untuk kedua peran. Build dengan `pio run -e buddy` untuk Deskmate, atau `pio run -e root` untuk root (menggunakan flag `NODE_ROOT`).
## Manajemen daya
- **Mode aktif:** Wi-Fi (root) dan mesh aktif. LD2410C rata-rata mengonsumsi sekitar 80 mA.
- **Mode tidak hadir:** setelah 5 menit tanpa kehadiran, sampling turun menjadi setiap 2 detik, OLED dimatikan, dan CPU masuk light sleep di antara sampel.
## Penggunaan Penyimpanan
- **Non Volatile Storage:** nama Deskmate dan room terakhir.
- **RAM:** antrean event saat MQTT terputus. Isinya hilang saat reboot.
## Catatan
- Semua Deskmate memakai satu password mesh.
- Sensor bisa salah mendeteksi, misalnya karena kipas atau tirai yang bergerak. Solusinya dengan membatasi area deteksi.
- Timestamp diberikan oleh Node-RED karena tidak ada RTC.
- Dashboard hanya bisa diakses di jaringan yang sama untuk saat ini, jika sempat nanti memakai Tailscale agar bisa diakses siapa saja yang terhubung Tailscale.
