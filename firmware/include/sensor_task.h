#pragma once
// sensorTask: membaca LD2410C lewat UART2, menerapkan distance gate dan
// debounce, lalu mengirim status kehadiran ke qSensor HANYA saat berubah.
// Core 1, prioritas 4, periode 500 ms (2 detik saat mode hemat).

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

// qSensor: queue milik tim (dibuat di main.cpp) yang dibaca pomodoroTask.
bool sensorStart(QueueHandle_t qSensor);

// true jika frame LD2410C masih diterima. Dipakai tampilan untuk tanda error.
bool sensorIsHealthy();
