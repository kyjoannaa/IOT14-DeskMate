#pragma once
// outputTask: membaca status diri (qUi) dan status jaringan (qDisplay milik C),
// menggambar OLED, membunyikan buzzer saat fase berganti, dan memutuskan
// mode hemat daya. Core 1, prioritas 3.

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

struct OutputPorts
{
    QueueHandle_t qUi = nullptr;  // wajib: snapshot dari pomodoroTask (Bagian A)
    QueueHandle_t qNet = nullptr; // boleh nullptr: status mesh dari meshTask (Bagian C)
};

bool outputStart(const OutputPorts &ports);
