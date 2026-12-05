# Deskmate
_**Deskmate**_ adalah teman belajar berbasis ESP32 dan FreeRTOS yang membantu mahasiswa dan pelajar menjaga fokus dengan teknik Pomodoro. Perangkat mendeteksi keberadaan pengguna di meja belajar menggunakan sensor LD2410C. Saat pengguna beranjak dari meja, sesi fokus dijeda otomatis. Timer Pomodoro (25 menit belajar, 5 menit istirahat, dan 15 menit istirahat panjang setelah 4 sesi) ditampilkan di layar OLED bersama jumlah Deskmate lain yang online dalam satu room belajar. Setiap Deskmate memiliki nama yang tersimpan permanen. Beberapa Deskmate dapat bergabung dalam satu room melalui mesh tanpa router. Data belajar dikirim lewat MQTT ke Node-RED untuk analitik dan ditampilkan di dashboard. Saat pengguna tidak terdeteksi selama 5 menit, perangkat masuk mode hemat daya (OLED dimatikan, CPU diturunkan ke 80 MHz, dan sampling sensor tiap 1 detik) agar daya hemat tanpa memutus mesh.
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
- Layar OLED menampilkan timer, sesi, status diri sendiri, serta jumlah Deskmate lain yang online dalam room yang sama.
- Nama disimpan di NVS, ditambah 4 karakter terakhir MAC address setelah tagar
- Room sebagai kelompok belajar. Pindah room dilakukan dengan tombol fisik (Tombol 3 pratinjau, Tombol 4 konfirmasi set room) atau dari dashboard.
- Mesh tanpa router. Hanya root (headless gateway) yang terhubung ke hotspot atau router untuk MQTT.
- Event belajar dikirim ke MQTT dan ditampilkan di dashboard Node-RED.
- Kendali jarak jauh dari dashboard: mulai, jeda, lanjut, reset, dan ganti room.
- Mode hemat daya saat pengguna tidak hadir selama 5 menit (CPU 80 MHz, OLED mati, sampling sensor tiap 1 detik tanpa memutus mesh).
## Arsitektur
### Sumber kontrol
Tombol fisik dan perintah dari dashboard masuk ke queue yang sama, yaitu `qCmd`. Dengan begitu `pomodoroTask` tetap menjadi satu-satunya pemilik state.
### Task FreeRTOS

|Task|Core|Prioritas|Pemicu|Fungsi|
|---|---|---|---|---|
|`buttonTask`|1|6|Semaphore dari ISR|Debouncing, tekan singkat dan tekan lama|
|`pomodoroTask`|1|5|`qSensor`, `qCmd`, `tickTimer`|Menjalankan FSM dan statistik|
|`sensorTask`|1|4|Periode 500 ms|Membaca UART LD2410C dan debouncing|
|`outputTask`|1|3|`qUi`, `qNetStatus`|OLED, buzzer, dan kebijakan hemat daya|
|`meshTask`|0|2|`qNetOut`, `mesh.update()`, `sweepTimer`|Mesh; satu-satunya task yang memanggil API mesh|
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
- Queue: `qSensor`, `qCmd`, `qUi`, `qNetOut`, `qNetStatus`, `gQMqttOut` (struct buffer; semua komunikasi lintas task bebas shared mutable state)
- `PeerTable::mutex` (static mutex) melindungi tabel Deskmate lain (`gPeerTable`).
- `std::atomic<bool>` melindungi flag mode hemat daya (`power_mode`) dan status kesehatan sensor (`sensorIsHealthy`).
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
|`deskmate/<room>/<id>/status`|Root ke broker (retained)|`id`, `name`, `room`, `online`, `state`, `remaining_sec`, `present`|
|`deskmate/<room>/<id>/event`|Root ke broker|`type` (`pomodoro_done`, `paused`, `resumed`, `absent`, `offline`), `id`, `name`, `room`, `state`, `remaining_sec`, `present`|
|`deskmate/<room>/<id>/cmd`|Node-RED ke broker, lalu root ke mesh|`cmd` (`start`, `pause`, `resume`, `reset`, `set_room`), `arg` (nama room untuk `set_room`)|
|`deskmate/system/root/status`|Root ke broker (LWT & birth, retained)|`online` (`true`/`false`), memicu cascade offline di Node-RED jika root terputus|

Last Will hanya dipasang oleh root, karena hanya root yang menjadi client MQTT. Status offline Deskmate lain dikirim oleh root berdasarkan `sweepTimer`. Saat Deskmate berpindah room, root otomatis menghapus retained message di room lama dengan payload kosong (`""`, `retained=true`).

### Format Paket Baku (Mesh & MQTT)
Semua key JSON dibakukan pada namespace `WireProto` di `include/net_module.h`.

**1. Paket Mesh (ringkas, Buddy ↔ Root):**
- Heartbeat / status (`t = "hb"`):
  `{"t":"hb","id":"2915472810","nm":"finpro#A1B2","rm":"room-1","st":"FOCUS","rem":1495,"prs":1,"seq":42}`
- Event (`t = "evt"`):
  `{"t":"evt","id":"2915472810","nm":"finpro#A1B2","rm":"room-1","ev":"pomodoro_done","st":"SHORT_BREAK","rem":300,"prs":1,"seq":43}`
- Perintah (`t = "cmd"`):
  `{"t":"cmd","dst":"2915472810","cmd":"set_room","arg":"room-2"}`

**2. Paket MQTT (eksplisit, Root ↔ Broker ↔ Node-RED):**
- `deskmate/<room>/<id>/status` (retained):
  `{"id":"2915472810","name":"finpro#A1B2","room":"room-1","online":true,"state":"FOCUS","remaining_sec":1495,"present":true}`
- `deskmate/<room>/<id>/event`:
  `{"type":"pomodoro_done","id":"2915472810","name":"finpro#A1B2","room":"room-1","state":"SHORT_BREAK","remaining_sec":300,"present":true}`
- `deskmate/<room>/<id>/cmd` (subscribe root: `deskmate/+/+/cmd`):
  `{"cmd":"start","arg":""}` atau `{"cmd":"set_room","arg":"room-2"}`
- `deskmate/system/root/status` (LWT & birth, retained):
  `{"id":"1234567890","name":"root1","online":true,"state":"ONLINE"}` (atau `"online":false,"state":"OFFLINE"` saat LWT)

Nilai baku `state`: `IDLE`, `FOCUS`, `SHORT_BREAK`, `LONG_BREAK`, `PAUSED_MANUAL`, `PAUSED_ABSENT`, `OFFLINE`.
Nilai baku `type` event: `pomodoro_done`, `paused`, `resumed`, `absent`, `offline`.
Nilai baku `cmd`: `start`, `pause`, `resume`, `reset`, `set_room`.
### Dashboard
Node-RED membaca event dan status, menyimpan data, menampilkan grafik, dan menyediakan kendali jarak jauh (`start`, `pause`, `resume`, `reset`, `set_room`). Notifikasi Telegram direncanakan sebagai pengembangan lanjutan dan belum diaktifkan pada tahap ini.
## Komponen fisik per Deskmate
- ESP32 DevKit V1 (ESP32-WROOM-32)
- Sensor LD2410C
- OLED 0,96″ 128×64 I2C (SSD1306) — atau OLED 0,91″ 128×32 I2C (SSD1306) menggunakan build flag `-DOLED_128X32` (`env:buddy_128x32`)
- Modul buzzer aktif 3-pin low-level trigger (VCC ke 3V3, I/O ke `GPIO 18`, aktif LOW). Opsional: unit tanpa buzzer memakai env `*_nobuzzer` (`-DNO_BUZZER`), notifikasi tetap tampil di OLED.
- Empat tombol (`INPUT_PULLUP` internal ke GND):
    - **Tombol 1 (`GPIO 25`):** mulai, jeda, atau lanjut. Tekan singkat.
    - **Tombol 2 (`GPIO 26`):** reset. Tekan lama 2 detik.
    - **Tombol 3 (`GPIO 27`):** pilih room. Tekan singkat untuk pratinjau room berikutnya di OLED (`room-1` → `room-2` → `room-3`); tekan lama 2 detik juga dapat mengonfirmasi. Hanya berlaku saat IDLE atau PAUSED.
    - **Tombol 4 (`GPIO 33`):** set room / konfirmasi pindah room. Tekan singkat untuk mengonfirmasi room yang sedang dipratinjau di OLED, menyimpannya ke NVS, dan memperbarui room di Mesh/Dashboard. Hanya berlaku saat IDLE atau PAUSED.
- Sumber daya (tambahan jika sempat): power bank 5 V, atau sel 18650 dengan TP4056 (dengan proteksi) dengan MT3608 yang diatur ke 5,0 V.
## Peran ESP32

|Bagian|Deskmate (`buddy`)|Root (`root`, headless gateway)|
|---|---|---|
|Sensor, FSM, OLED, buzzer, tombol|Ya|Tidak|
|Mesh|Ya|Ya, dengan `setRoot(true)`|
|Wi-Fi ke hotspot atau router|Tidak|Ya|
|Client MQTT dan `mqttTask`|Tidak|Ya|
Kode firmware sama untuk kedua peran. Build dengan `pio run -e buddy` untuk Deskmate (OLED 128×64), `pio run -e buddy_128x32` untuk Deskmate dengan OLED 0,91″ 128×32 (`-DOLED_128X32`), atau `pio run -e root` untuk root headless (menggunakan flag `NODE_ROOT` / `ROLE_ROOT`). Untuk unit tanpa buzzer: `pio run -e buddy_nobuzzer` (128×64) atau `pio run -e buddy_128x32_nobuzzer` (128×32).
## Manajemen daya
- **Mode aktif:** Wi-Fi (root) dan mesh aktif. LD2410C rata-rata mengonsumsi sekitar 80 mA.
- **Mode tidak hadir:** setelah 5 menit tanpa kehadiran dan aktivitas, sampling sensor turun menjadi setiap 1 detik, panel OLED dimatikan (`setPowerSave`), dan frekuensi CPU diturunkan dari 240 MHz ke 80 MHz (tanpa light sleep agar radio Wi-Fi / painlessMesh tetap terhubung).
## Penggunaan Penyimpanan
- **Non Volatile Storage:** nama Deskmate dan room terakhir.
- **RAM:** antrean event saat MQTT terputus. Isinya hilang saat reboot.
## Catatan
- Folder `firmware/` adalah arsip versi awal Bagian A dan tidak dipakai lagi (lihat `firmware/ARCHIVED.md`). Build dan flash selalu dari `platformio.ini` di root.
- Semua Deskmate memakai satu password mesh.
- Sensor bisa salah mendeteksi, misalnya karena kipas atau tirai yang bergerak. Solusinya dengan membatasi area deteksi.
- Timestamp diberikan oleh Node-RED karena tidak ada RTC.
- Dashboard hanya bisa diakses di jaringan yang sama untuk saat ini, jika sempat nanti memakai Tailscale agar bisa diakses siapa saja yang terhubung Tailscale.
