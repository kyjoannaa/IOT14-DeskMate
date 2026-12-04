#include "beep_player.h"

namespace
{
    const uint16_t kFocusDone[] = {150, 100, 150, 100, 150};
    const uint16_t kBreakDone[] = {600};
}

void BeepPlayer::start(Beep b, uint32_t nowMs)
{
    switch (b)
    {
    case Beep::FocusDone:
        steps_ = kFocusDone;
        count_ = sizeof(kFocusDone) / sizeof(kFocusDone[0]);
        break;
    case Beep::BreakDone:
        steps_ = kBreakDone;
        count_ = sizeof(kBreakDone) / sizeof(kBreakDone[0]);
        break;
    case Beep::None:
        steps_ = nullptr;
        count_ = 0;
        break;
    }
    idx_ = 0;
    stepStart_ = nowMs;
}

bool BeepPlayer::update(uint32_t nowMs)
{
    // while: kalau update() terlambat dipanggil, langkah yang terlewat dilompati
    while (steps_ != nullptr && nowMs - stepStart_ >= steps_[idx_])
    {
        stepStart_ += steps_[idx_];
        if (++idx_ >= count_)
            steps_ = nullptr;
    }
    return steps_ != nullptr && (idx_ % 2 == 0); // langkah genap = nyala
}
