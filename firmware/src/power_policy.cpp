#include "power_policy.h"

bool PowerPolicy::update(bool present, bool activity, uint32_t nowMs)
{
    if (!started_)
    {
        started_ = true;
        lastActive_ = nowMs;
    }
    if (present || activity)
        lastActive_ = nowMs;
    low_ = !present && (nowMs - lastActive_ >= idleMs_);
    return low_;
}
