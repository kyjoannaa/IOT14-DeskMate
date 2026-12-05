#pragma once
// Pemutar pola buzzer tanpa blocking. outputTask memanggil update() secara
// berkala dan menulis hasilnya ke pin buzzer, jadi layar tidak macet
// selama buzzer bunyi.

#include <stdint.h>

enum class Beep : uint8_t
{
    None = 0,
    FocusDone, // sesi fokus selesai: 3 bunyi pendek
    BreakDone  // istirahat selesai: 1 bunyi panjang
};

class BeepPlayer
{
public:
    void start(Beep b, uint32_t nowMs);
    // Return true jika buzzer harus menyala saat ini.
    bool update(uint32_t nowMs);
    bool active() const { return steps_ != nullptr; }

private:
    const uint16_t *steps_ = nullptr; // durasi bergantian: nyala, mati, nyala, ...
    uint8_t count_ = 0;
    uint8_t idx_ = 0;
    uint32_t stepStart_ = 0;
};
