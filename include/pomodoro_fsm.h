#pragma once
// pomodoro logic test w native env directly without esp

#include <stdint.h>
#include "events.h"

struct FsmConfig
{
    uint16_t focusSec = 25 * 60;
    uint16_t shortBreakSec = 5 * 60;
    uint16_t longBreakSec = 15 * 60;
    uint8_t sessionsPerLong = 4;
    const char *const *rooms = nullptr;
    uint8_t roomCount = 0;
};

struct FsmResult
{
    bool stateChanged = false;
    bool sessionDone = false;       // after focus session is done
    bool roomChanged = false;       // if room confirmed/changed --> save to nvs again
    bool armAbsentTimer = false;    // start counting from 0 to 60s when user is not around
    bool cancelAbsentTimer = false; // stop absent timer
};

class PomodoroFsm
{
public:
    explicit PomodoroFsm(const FsmConfig &cfg);

    void restoreRoom(const char *room);

    FsmResult onCommand(CmdType cmd, const char *roomArg = nullptr);
    FsmResult onTick();
    FsmResult onPresence(bool present);
    FsmResult onAbsentTimeout();

    PomodoroState state() const { return state_; }
    uint16_t remSec() const { return remSec_; }
    bool present() const { return present_; }
    const char *room() const { return room_; }
    const char *previewRoom() const { return previewRoom_; }
    bool hasRoomPreview() const { return previewRoom_[0] != '\0'; }
    uint8_t sessionCount() const { return sessionCount_; }

private:
    bool isPaused() const;
    bool isRunning() const; // FOCUS, SHORT_BREAK, or LONG_BREAK
    bool canChangeRoom() const;
    bool applyRoom(const char *name); // true if room changed
    void cancelRoomPreview();
    void enterFocus(FsmResult &r, uint16_t sec);
    void disarmAbsent(FsmResult &r);
    FsmResult start();
    FsmResult pause();
    FsmResult resume();
    FsmResult reset();
    FsmResult setRoomCmd(const char *name);
    FsmResult stepRoomPreview(int8_t delta);
    FsmResult confirmRoomPreview();
    FsmResult completePhase();

    FsmConfig cfg_;
    PomodoroState state_ = PomodoroState::Idle;
    uint16_t remSec_ = 0;
    uint8_t sessionCount_ = 0;
    bool present_ = false;
    bool absentArmed_ = false; // true only at FOCUS and waiting for 60s absent timeout
    char room_[kRoomLen] = "room-1";
    char previewRoom_[kRoomLen] = {0};
};
