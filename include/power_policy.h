#pragma once
// Keputusan kapan masuk mode hemat daya. Mode hemat aktif jika pengguna
// tidak hadir DAN tidak ada aktivitas (state, room, atau nama berubah)
// selama idleMs. Kembali normal begitu hadir atau ada aktivitas.
//
// Catatan desain: tidak memakai light sleep, karena light sleep mematikan
// radio sehingga node putus dari mesh

#include <stdint.h>

class PowerPolicy
{
public:
    explicit PowerPolicy(uint32_t idleMs) : idleMs_(idleMs) {}

    // Return true jika sekarang harus mode hemat.
    bool update(bool present, bool activity, uint32_t nowMs);
    bool lowPower() const { return low_; }

private:
    uint32_t idleMs_;
    uint32_t lastActive_ = 0;
    bool started_ = false;
    bool low_ = false;
};
