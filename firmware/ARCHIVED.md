# ARSIP — jangan di-build / di-flash

Folder `firmware/` adalah versi awal Bagian A (FSM Pomodoro, tombol, NVS) sebelum
semua bagian (A, B, C) digabung ke root proyek.

- Kode di sini **sudah usang** dan berbeda dengan `src/` di root
  (`main.cpp`, `pomodoro_fsm.cpp`, `pomodoro_task.cpp`, `button_task.cpp`).
- Tidak berisi sensor LD2410C, OLED, buzzer, maupun mesh/MQTT.
- Firmware yang dipakai: `platformio.ini` di root proyek
  (`pio run -e buddy`, `pio run -e buddy_128x32`, `pio run -e root`).

Disimpan hanya sebagai riwayat pengerjaan.
