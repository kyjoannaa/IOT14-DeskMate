//   - SensorEvent, DisplayPomodoro, PomodoroState (6 state): events.h Bagian A
//   - DisplayNetStatus {meshConnected, mqttConnected, onlinePeers}: events.h Bagian C
// klo pake versi lain nnt ganti bagian yang ditandai yg "ALTERNATIF"

#include "b_bridge.h"
#include <string.h>
#include "events.h"

namespace
{
    UiPhase toPhase(PomodoroState s)
    {
        switch (s)
        {
        case PomodoroState::Idle:
            return UiPhase::Idle;
        case PomodoroState::Focus:
            return UiPhase::Focus;
        case PomodoroState::ShortBreak:
            return UiPhase::ShortBreak;
        case PomodoroState::LongBreak:
            return UiPhase::LongBreak;
        case PomodoroState::PausedManual:
            return UiPhase::PausedManual;
        case PomodoroState::PausedAbsent:
            return UiPhase::PausedAbsent;
        }
        return UiPhase::Idle;
        // ALTERNATIF, kalau pake snum 4 state mirip C jadinya:
        //   Idle -> Idle, Work -> Focus, Paused -> PausedManual, Break -> ShortBreak
    }

    template <size_t N, size_t M>
    void copyText(char (&dst)[N], const char (&src)[M])
    {
        const size_t n = (N < M ? N : M) - 1;
        strncpy(dst, src, n);
        dst[n] = '\0';
    }
}

bool bridgeSendPresence(QueueHandle_t qSensor, bool present, TickType_t wait)
{
    if (qSensor == nullptr)
        return false;
    SensorEvent e;
    e.present = present;
    return xQueueSend(qSensor, &e, wait) == pdTRUE;
}

bool bridgeReceiveSelf(QueueHandle_t qUi, SelfView &out, TickType_t wait)
{
    if (qUi == nullptr)
        return false;
    DisplayPomodoro d;
    if (xQueueReceive(qUi, &d, wait) != pdTRUE)
        return false;
    out.phase = toPhase(d.state);
    out.remSec = d.remSec;
    out.present = d.present;
    copyText(out.name, d.name);
    copyText(out.room, d.room);
    copyText(out.previewRoom, d.previewRoom);
    return true;
}

bool bridgeReceiveNet(QueueHandle_t qNet, NetView &out)
{
    if (qNet == nullptr)
        return false;
    DisplayNetStatus n;
    if (xQueueReceive(qNet, &n, 0) != pdTRUE)
        return false;
    out.meshOk = n.meshConnected;
    out.mqttOk = n.mqttConnected;
    out.onlinePeers = n.onlinePeers;
    // ALTERNATIF, kalau misal DisplayNetStatus pake versi A (dengan peers[]) yang dipakai:
    //   out.onlinePeers = 0;
    //   for (uint8_t i = 0; i < n.peerCount && i < kMaxPeers; i++)
    //       if (n.peers[i].online) out.onlinePeers++;
    return true;
}
