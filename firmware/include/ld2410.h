#pragma once
// Parser frame laporan LD2410C (sensor -> ESP32)
// bisa diuji di laptop dengan `pio test -e native`.
//
// Format frame (mode dasar, total 23 byte):
//   F4 F3 F2 F1        header
//   0D 00              panjang data (little-endian) = 13
//   02                 tipe data: 02 = dasar, 01 = engineering
//   AA                 penanda awal data
//   ss                 status target: 0 kosong, 1 bergerak, 2 diam, 3 keduanya
//   mm mm              jarak target bergerak (cm, little-endian)
//   me                 energi target bergerak (0-100)
//   dd dd              jarak target diam (cm)
//   de                 energi target diam (0-100)
//   xx xx              jarak deteksi (cm)
//   55 00              penanda akhir data + byte kalibrasi
//   F8 F7 F6 F5        footer
// Mode engineering menambah data per-gate setelah jarak deteksi; parser
// tetap mengambil field dasar di posisi yang sama.

#include <stdint.h>

struct Ld2410Report
{
    uint8_t targetState = 0;
    uint16_t movingCm = 0;
    uint8_t movingEnergy = 0;
    uint16_t stationaryCm = 0;
    uint8_t stationaryEnergy = 0;
    uint16_t detectCm = 0;
};

class Ld2410Parser
{
public:
    // Masukkan satu byte dari UART. Return true jika byte ini menutup
    // satu frame yang valid; hasilnya ada di report().
    bool feed(uint8_t b);

    const Ld2410Report &report() const { return report_; }
    uint32_t badFrames() const { return badFrames_; }

private:
    static constexpr uint16_t kMaxData = 64; // engineering = 35 byte
    enum class Step : uint8_t
    {
        Header,
        Length,
        Body
    };

    void restart();
    bool finishFrame();

    Step step_ = Step::Header;
    uint16_t idx_ = 0;
    uint16_t len_ = 0;
    uint8_t buf_[kMaxData + 4] = {0}; // data + 4 byte footer
    Ld2410Report report_;
    uint32_t badFrames_ = 0;
};

// Distance gate: true jika ada target (bergerak atau diam) dalam maxCm.
// Status 4-6 (proses kalibrasi noise) dianggap tidak ada target.
bool ld2410TargetWithin(const Ld2410Report &r, uint16_t maxCm);
