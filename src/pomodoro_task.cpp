#include "pomodoro_task.h"
#include <Arduino.h>
#include <string.h>
#include "config.h"
#include "events.h"
#include "freertos/timers.h"
#include "nvs_store.h"
#include "pomodoro_fsm.h"
#include "queues.h"

namespace
{
    enum class TimerMsg : uint8_t
    {
        Tick,
        AbsentTimeout,
        Heartbeat
    };

    const char *const kRooms[] = ROOM_LIST;
    constexpr uint8_t kRoomCount = sizeof(kRooms) / sizeof(kRooms[0]);

    FsmConfig makeConfig()
    {
        FsmConfig c;
        c.focusSec = FOCUS_MIN * 60;
        c.shortBreakSec = SHORT_BREAK_MIN * 60;
        c.longBreakSec = LONG_BREAK_MIN * 60;
        c.sessionsPerLong = SESSIONS_PER_LONG;
        c.rooms = kRooms;
        c.roomCount = kRoomCount;
        return c;
    }

    PomodoroFsm gFsm(makeConfig());
    char gDisplayName[kNameLen] = {0};
    QueueHandle_t gTimerQ = nullptr;
    QueueSetHandle_t gSet = nullptr;
    TimerHandle_t gTickTimer = nullptr;
    TimerHandle_t gAbsentTimer = nullptr;
    TimerHandle_t gHeartbeatTimer = nullptr;

    // Callback timer (never blocks)
    void sendTimerMsg(TimerMsg m) { xQueueSend(gTimerQ, &m, 0); }
    void tickCb(TimerHandle_t) { sendTimerMsg(TimerMsg::Tick); }
    void absentCb(TimerHandle_t) { sendTimerMsg(TimerMsg::AbsentTimeout); }
    void heartbeatCb(TimerHandle_t) { sendTimerMsg(TimerMsg::Heartbeat); }

    void publishUi()
    {
        DisplayPomodoro d;
        d.state = gFsm.state();
        d.remSec = gFsm.remSec();
        d.present = gFsm.present();
        strncpy(d.name, gDisplayName, kNameLen - 1);
        strncpy(d.room, gFsm.room(), kRoomLen - 1);
        strncpy(d.previewRoom, gFsm.previewRoom(), kRoomLen - 1);
        xQueueOverwrite(qUi, &d);
    }

    void publishNet(NetEventType type)
    {
        NetOutEvent e;
        e.type = type;
        e.state = gFsm.state();
        e.remSec = gFsm.remSec();
        e.present = gFsm.present();
        strncpy(e.name, gDisplayName, kNameLen - 1);
        strncpy(e.room, gFsm.room(), kRoomLen - 1);
        const TickType_t wait = (type == NetEventType::Heartbeat) ? 0 : pdMS_TO_TICKS(100);
        xQueueSend(qNetOut, &e, wait);
    }

    void applyResult(const FsmResult &r)
    {
        if (r.armAbsentTimer)
            xTimerReset(gAbsentTimer, 0);
        if (r.cancelAbsentTimer)
            xTimerStop(gAbsentTimer, 0);
        if (r.roomChanged)
        {
            nvsSaveRoom(gFsm.room());
            publishNet(NetEventType::Heartbeat);
        }
        if (r.sessionDone)
            publishNet(NetEventType::SessionDone);
        if (r.stateChanged)
            publishNet(NetEventType::StateChange);
    }

    void handleCommand(CmdEvent c)
    {
        c.room[kRoomLen - 1] = '\0';
        applyResult(gFsm.onCommand(c.cmd, c.room));
        publishUi();
    }

    void handlePresence(bool present)
    {
        const bool before = gFsm.present();
        const FsmResult r = gFsm.onPresence(present);
        if (before != present)
            publishNet(NetEventType::PresenceChange);
        applyResult(r);
        publishUi();
    }

    void handleTimer(TimerMsg m)
    {
        switch (m)
        {
        case TimerMsg::Tick:
            applyResult(gFsm.onTick());
            publishUi();
            break;
        case TimerMsg::AbsentTimeout:
            applyResult(gFsm.onAbsentTimeout());
            publishUi();
            break;
        case TimerMsg::Heartbeat:
            publishNet(NetEventType::Heartbeat);
            break;
        }
    }

    void pomodoroLoop(void *)
    {
        // Kirim snapshot awal agar OLED langsung menampilkan status IDLE saat boot
        publishUi();
        publishNet(NetEventType::Heartbeat);

        for (;;)
        {
            QueueSetMemberHandle_t m = xQueueSelectFromSet(gSet, portMAX_DELAY);
            if (m == qCmd)
            {
                CmdEvent c;
                if (xQueueReceive(qCmd, &c, 0) == pdTRUE)
                    handleCommand(c);
            }
            else if (m == qSensor)
            {
                SensorEvent s;
                if (xQueueReceive(qSensor, &s, 0) == pdTRUE)
                    handlePresence(s.present);
            }
            else if (m == gTimerQ)
            {
                TimerMsg t = TimerMsg::Tick;
                if (xQueueReceive(gTimerQ, &t, 0) == pdTRUE)
                    handleTimer(t);
            }
        }
    }
}

bool pomodoroInit()
{
    char baseName[7] = {0};
    char room[kRoomLen] = {0};
    nvsLoadIdentity(baseName, room);
    buildDisplayName(baseName, gDisplayName);
    gFsm.restoreRoom(room);

    gTimerQ = xQueueCreate(kTimerQLen, sizeof(TimerMsg));
    gSet = xQueueCreateSet(kCmdQLen + kSensorQLen + kTimerQLen);
    if (gTimerQ == nullptr || gSet == nullptr)
        return false;
    if (xQueueAddToSet(qCmd, gSet) != pdPASS)
        return false;
    if (xQueueAddToSet(qSensor, gSet) != pdPASS)
        return false;
    if (xQueueAddToSet(gTimerQ, gSet) != pdPASS)
        return false;

    gTickTimer = xTimerCreate("tick", pdMS_TO_TICKS(1000), pdTRUE, nullptr, tickCb);
    gAbsentTimer = xTimerCreate("absent", pdMS_TO_TICKS(ABSENT_TIMEOUT_S * 1000), pdFALSE,
                                nullptr, absentCb);
    gHeartbeatTimer = xTimerCreate("heartbeat", pdMS_TO_TICKS(HEARTBEAT_MS), pdTRUE, nullptr,
                                   heartbeatCb);
    if (gTickTimer == nullptr || gAbsentTimer == nullptr || gHeartbeatTimer == nullptr)
    {
        return false;
    }
    xTimerStart(gTickTimer, 0);
    xTimerStart(gHeartbeatTimer, 0);
    return true;
}

bool pomodoroStart()
{
    return xTaskCreatePinnedToCore(pomodoroLoop, "pomodoro", 4096, nullptr, 5, nullptr, 1) ==
           pdPASS;
}

const char *pomodoroDisplayName()
{
    return gDisplayName;
}

const char *pomodoroCurrentRoom()
{
    return gFsm.room();
}
