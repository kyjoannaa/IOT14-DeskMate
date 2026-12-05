#pragma once
// Semua kode gambar OLED ada di display_ui.cpp. File lain tidak memanggil
// U8g2 langsung, jadi desain dari Figma cukup diterjemahkan di satu file ini.

#include <stdint.h>
#include "b_types.h"

// data yang dibutuhkan untuk menggambar satu layar.
struct ScreenModel
{
    SelfView self;
    NetView net;
    bool hasNet = false;         // sudah pernah menerima status dari meshTask?
    bool sensorOk = true;        // false = frame LD2410C tidak diterima
    uint8_t session = 0;         // 0 saat IDLE, selain itu 1..sessionsPerLong
    uint8_t sessionsPerLong = 4;
    UiToast toast = UiToast::None;
};

bool displayBegin();                    // inisialisasi I2C + OLED
void displayDraw(const ScreenModel &m); // gambar ulang layar
void displaySetPower(bool on);          // false = OLED mati (mode hemat)
