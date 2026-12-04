#pragma once
// Penghubung Bagian B dengan kontrak tim (events.h).
// HANYA b_bridge.cpp yang meng-include events.h. Kalau saat penggabungan
// struct atau enum tim berubah, cukup b_bridge.cpp yang disesuaikan.

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "b_types.h"

// sensorTask -> pomodoroTask (Bagian A): kirim status kehadiran ke qSensor.
bool bridgeSendPresence(QueueHandle_t qSensor, bool present, TickType_t wait);

// pomodoroTask (Bagian A) -> outputTask: ambil snapshot status diri dari qUi.
bool bridgeReceiveSelf(QueueHandle_t qUi, SelfView &out, TickType_t wait);

// meshTask (Bagian C) -> outputTask: ambil status jaringan, tanpa menunggu.
bool bridgeReceiveNet(QueueHandle_t qNet, NetView &out);
