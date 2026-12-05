#include "presence_filter.h"

bool PresenceFilter::update(bool raw, uint32_t nowMs)
{
    if (raw == stable_)
    {
        pending_ = false; // kedipan sesaat, batalkan
        return false;
    }
    if (!pending_)
    {
        pending_ = true;
        since_ = nowMs;
    }
    const uint32_t need = raw ? onMs_ : offMs_;
    if (nowMs - since_ >= need) // aman walau millis() overflow
    {
        stable_ = raw;
        pending_ = false;
        return true;
    }
    return false;
}
