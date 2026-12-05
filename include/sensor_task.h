#pragma once
// sensorTask: membaca LD2410C lewat UART2, menerapkan distance gate dan
// debounce, lalu mengirim status kehadiran ke qSensor HANYA saat berubah.
// Core 1, prioritas 4, periode 500 ms (1 detik saat mode hemat).

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

// qSensor: queue milik tim (dibuat di main.cpp) yang dibaca pomodoroTask.
bool sensorStart(QueueHandle_t qSensor);

// true jika frame LD2410C masih diterima. Dipakai tampilan untuk tanda error.
bool sensorIsHealthy();

// Diagnostik lewat Serial Monitor (dicetak oleh sensorTask sendiri, aman antar-task):
//   sensorRequestDiag()     -> cetak satu baris status radar pada sampel berikutnya
//   sensorSetStream(true)   -> cetak status radar di setiap sampel (500 ms)
void sensorRequestDiag();
void sensorSetStream(bool on);
