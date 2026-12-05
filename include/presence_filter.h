#pragma once
// Debounce kehadiran berbasis waktu. Pembacaan mentah harus berubah dan
// bertahan selama onMs (jadi hadir) atau offMs (jadi pergi) sebelum
// status stabil ikut berubah. Karena berbasis waktu, hasilnya sama saja
// walau periode sampling berubah dari 500 ms ke 1 detik.

#include <stdint.h>

class PresenceFilter
{
public:
    PresenceFilter(uint32_t onMs, uint32_t offMs) : onMs_(onMs), offMs_(offMs) {}

    // Return true hanya saat status stabil berubah.
    bool update(bool raw, uint32_t nowMs);
    bool present() const { return stable_; }

private:
    uint32_t onMs_;
    uint32_t offMs_;
    bool stable_ = false;
    bool pending_ = false;  // pembacaan mentah sedang berbeda dari stable_
    uint32_t since_ = 0;    // sejak kapan berbeda
};
