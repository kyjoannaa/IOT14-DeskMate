#include "ld2410.h"

namespace
{
    constexpr uint8_t kHeader[4] = {0xF4, 0xF3, 0xF2, 0xF1};
    constexpr uint8_t kFooter[4] = {0xF8, 0xF7, 0xF6, 0xF5};
    constexpr uint16_t kMinData = 13; // panjang data mode dasar

    uint16_t le16(const uint8_t *p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
}

void Ld2410Parser::restart()
{
    step_ = Step::Header;
    idx_ = 0;
    len_ = 0;
}

bool Ld2410Parser::feed(uint8_t b)
{
    switch (step_)
    {
    case Step::Header:
        if (b == kHeader[idx_])
        {
            if (++idx_ == 4)
            {
                step_ = Step::Length;
                idx_ = 0;
            }
        }
        else
        {
            // Byte salah: mulai cari header lagi. Kalau byte ini F4,
            // bisa jadi awal header baru.
            idx_ = (b == kHeader[0]) ? 1 : 0;
        }
        return false;

    case Step::Length:
        if (idx_ == 0)
        {
            len_ = b;
            idx_ = 1;
            return false;
        }
        len_ |= static_cast<uint16_t>(b) << 8;
        if (len_ < kMinData || len_ > kMaxData)
        {
            badFrames_++;
            restart();
            return false;
        }
        step_ = Step::Body;
        idx_ = 0;
        return false;

    case Step::Body:
        buf_[idx_++] = b;
        if (idx_ < len_ + 4)
            return false;
        {
            const bool ok = finishFrame();
            restart();
            return ok;
        }
    }
    return false;
}

bool Ld2410Parser::finishFrame()
{
    const uint8_t *data = buf_;
    const uint8_t *footer = buf_ + len_;
    for (uint8_t i = 0; i < 4; i++)
    {
        if (footer[i] != kFooter[i])
        {
            badFrames_++;
            return false;
        }
    }
    const bool typeOk = data[0] == 0x01 || data[0] == 0x02;
    if (!typeOk || data[1] != 0xAA || data[len_ - 2] != 0x55)
    {
        badFrames_++;
        return false;
    }

    report_.targetState = data[2];
    report_.movingCm = le16(&data[3]);
    report_.movingEnergy = data[5];
    report_.stationaryCm = le16(&data[6]);
    report_.stationaryEnergy = data[8];
    report_.detectCm = le16(&data[9]);
    return true;
}

bool ld2410TargetWithin(const Ld2410Report &r, uint16_t maxCm)
{
    if (r.targetState > 3)
        return false;
    const bool moving = (r.targetState & 0x01) && r.movingCm <= maxCm;
    const bool still = (r.targetState & 0x02) && r.stationaryCm <= maxCm;
    return moving || still;
}
