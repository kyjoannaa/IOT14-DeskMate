#include "pomodoro_fsm.h"

#include <string.h>

PomodoroFsm::PomodoroFsm(const FsmConfig &cfg) : cfg_(cfg) {}

void PomodoroFsm::restoreRoom(const char *room)
{
    cancelRoomPreview();
    applyRoom(room);
}

FsmResult PomodoroFsm::onCommand(CmdType cmd, const char *roomArg)
{
    switch (cmd)
    {
    case CmdType::Toggle:
        if (state_ == PomodoroState::Idle)
            return start();
        if (state_ == PomodoroState::Focus)
            return pause();
        if (isPaused())
            return resume();
        return FsmResult{};
    case CmdType::Start:
        return start();
    case CmdType::Pause:
        return pause();
    case CmdType::Resume:
        return resume();
    case CmdType::Reset:
        return reset();
    case CmdType::SetRoom:
        return setRoomCmd(roomArg);
    case CmdType::RoomNext:
        return stepRoomPreview(+1);
    case CmdType::RoomPrev:
        return stepRoomPreview(-1);
    case CmdType::RoomConfirm:
        return confirmRoomPreview();
    case CmdType::None:
        break;
    }
    return FsmResult{};
}

FsmResult PomodoroFsm::onTick()
{
    FsmResult r;
    if (!isRunning())
        return r;
    if (remSec_ > 0)
        --remSec_;
    if (remSec_ == 0)
        return completePhase();
    return r;
}

FsmResult PomodoroFsm::onPresence(bool present)
{
    FsmResult r;
    present_ = present;
    switch (state_)
    {
    case PomodoroState::Focus:
        if (present)
        {
            disarmAbsent(r);
        }
        else if (!absentArmed_)
        {
            absentArmed_ = true;
            r.armAbsentTimer = true;
        }
        break;
    case PomodoroState::PausedAbsent:
        if (present)
            enterFocus(r, remSec_);
        break;
    default:
        break;
    }
    return r;
}

FsmResult PomodoroFsm::onAbsentTimeout()
{
    FsmResult r;
    absentArmed_ = false;
    if (state_ == PomodoroState::Focus && !present_)
    {
        state_ = PomodoroState::PausedAbsent;
        r.stateChanged = true;
    }
    return r;
}

FsmResult PomodoroFsm::start()
{
    FsmResult r;
    if (state_ != PomodoroState::Idle)
        return r;
    enterFocus(r, cfg_.focusSec);
    return r;
}

FsmResult PomodoroFsm::pause()
{
    FsmResult r;
    if (state_ != PomodoroState::Focus)
        return r;
    disarmAbsent(r);
    state_ = PomodoroState::PausedManual;
    r.stateChanged = true;
    return r;
}

FsmResult PomodoroFsm::resume()
{
    FsmResult r;
    if (!isPaused())
        return r;
    enterFocus(r, remSec_);
    return r;
}

FsmResult PomodoroFsm::reset()
{
    FsmResult r;
    cancelRoomPreview();
    if (state_ == PomodoroState::Idle)
        return r;
    disarmAbsent(r);
    state_ = PomodoroState::Idle;
    remSec_ = 0;
    sessionCount_ = 0;
    r.stateChanged = true;
    return r;
}

FsmResult PomodoroFsm::setRoomCmd(const char *name)
{
    FsmResult r;
    if (!canChangeRoom())
        return r;
    cancelRoomPreview();
    r.roomChanged = applyRoom(name);
    return r;
}

FsmResult PomodoroFsm::stepRoomPreview(int8_t delta)
{
    FsmResult r;
    if (!canChangeRoom() || cfg_.roomCount == 0)
        return r;

    const char *base = hasRoomPreview() ? previewRoom_ : room_;
    uint8_t idx = 0;
    for (uint8_t i = 0; i < cfg_.roomCount; i++)
    {
        if (strcmp(cfg_.rooms[i], base) == 0)
        {
            idx = i;
            break;
        }
    }

    const int nextIdx = (static_cast<int>(idx) + static_cast<int>(cfg_.roomCount) + delta) %
                        static_cast<int>(cfg_.roomCount);
    memset(previewRoom_, 0, sizeof(previewRoom_));
    strncpy(previewRoom_, cfg_.rooms[nextIdx], kRoomLen - 1);
    return r;
}

FsmResult PomodoroFsm::confirmRoomPreview()
{
    FsmResult r;
    if (!canChangeRoom() || !hasRoomPreview())
        return r;

    char target[kRoomLen] = {0};
    strncpy(target, previewRoom_, kRoomLen - 1);
    cancelRoomPreview();
    r.roomChanged = applyRoom(target);
    return r;
}

FsmResult PomodoroFsm::completePhase()
{
    FsmResult r;
    if (state_ == PomodoroState::Focus)
    {
        disarmAbsent(r);
        r.sessionDone = true;
        sessionCount_++;
        const bool isLong = cfg_.sessionsPerLong > 0 && (sessionCount_ % cfg_.sessionsPerLong) == 0;
        state_ = isLong ? PomodoroState::LongBreak : PomodoroState::ShortBreak;
        remSec_ = isLong ? cfg_.longBreakSec : cfg_.shortBreakSec;
        r.stateChanged = true;
    }
    else
    {
        enterFocus(r, cfg_.focusSec);
    }
    return r;
}

// helper

bool PomodoroFsm::isPaused() const
{
    return state_ == PomodoroState::PausedManual || state_ == PomodoroState::PausedAbsent;
}

bool PomodoroFsm::isRunning() const
{
    return state_ == PomodoroState::Focus || state_ == PomodoroState::ShortBreak ||
           state_ == PomodoroState::LongBreak;
}

bool PomodoroFsm::canChangeRoom() const
{
    return state_ == PomodoroState::Idle || isPaused();
}

bool PomodoroFsm::applyRoom(const char *name)
{
    if (name == nullptr || name[0] == '\0')
        return false;
    char next[kRoomLen] = {0};
    strncpy(next, name, kRoomLen - 1);
    if (strcmp(next, room_) == 0)
        return false;
    memcpy(room_, next, kRoomLen);
    return true;
}

void PomodoroFsm::cancelRoomPreview()
{
    previewRoom_[0] = '\0';
}

void PomodoroFsm::enterFocus(FsmResult &r, uint16_t sec)
{
    cancelRoomPreview();
    state_ = PomodoroState::Focus;
    remSec_ = sec;
    r.stateChanged = true;
    if (!present_ && !absentArmed_)
    {
        absentArmed_ = true;
        r.armAbsentTimer = true;
    }
}

void PomodoroFsm::disarmAbsent(FsmResult &r)
{
    if (absentArmed_)
    {
        absentArmed_ = false;
        r.cancelAbsentTimer = true;
    }
}
