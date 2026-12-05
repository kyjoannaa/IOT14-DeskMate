#include "output_task.h"
#include <Arduino.h>
#include "b_bridge.h"
#include "beep_player.h"
#include "config_b.h"
#include "display_ui.h"
#include "power_mode.h"
#include "power_policy.h"
#include "sensor_task.h"
#include "ui_tracker.h"

namespace
{
    constexpr uint32_t kToastMs = 3000; // lama pesan singkat tampil

    OutputPorts gPorts;
    UiTracker gTracker(UI_SESSIONS_PER_LONG);
    BeepPlayer gBeep;
    PowerPolicy gPolicy(POWER_IDLE_MS);
    ScreenModel gModel;
    bool gHaveSelf = false; // sudah pernah menerima qUi?
    uint32_t gToastUntil = 0;

    void showToast(UiToast t, uint32_t now)
    {
        gModel.toast = t;
        gToastUntil = now + kToastMs;
    }

    void logStack()
    {
#if DEBUG_STACK
        static uint32_t last = 0;
        if (millis() - last >= 30000)
        {
            last = millis();
            Serial.printf("[stack] outputTask sisa minimum %u byte\n",
                          static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
        }
#endif
    }

    void outputLoop(void *)
    {
        gModel.sessionsPerLong = UI_SESSIONS_PER_LONG;
        for (;;)
        {
            // Saat buzzer bunyi, bangun tiap 20 ms untuk mengatur pola.
            // Selain itu cukup tunggu qUi (pomodoroTask mengirim tiap detik).
            const TickType_t wait = gBeep.active() ? pdMS_TO_TICKS(20) : pdMS_TO_TICKS(1000);
            bool redraw = false;
            bool activity = false;

            SelfView v;
            if (bridgeReceiveSelf(gPorts.qUi, v, wait))
            {
                const uint32_t now = millis();
                const UiChange c = gTracker.update(v);
                if (c.beep != Beep::None)
                {
#if HAS_BUZZER
                    gBeep.start(c.beep, now);
#endif
                    showToast(c.beep == Beep::FocusDone ? UiToast::FocusDone : UiToast::BreakDone,
                              now);
                }
                else if (c.roomChanged)
                {
                    showToast(UiToast::RoomChanged, now);
                }
                activity = c.stateChanged || c.otherChanged;
                gModel.self = v;
                gModel.session = gTracker.sessionNumber();
                gHaveSelf = true;
                redraw = true;
            }

            NetView n;
            if (bridgeReceiveNet(gPorts.qNet, n))
            {
                gModel.net = n;
                gModel.hasNet = true;
                redraw = true;
            }

            const uint32_t now = millis();
#if HAS_BUZZER
            digitalWrite(PIN_BUZZER, gBeep.update(now) ? BUZZER_ON_LEVEL : !BUZZER_ON_LEVEL);
#endif

            if (gModel.toast != UiToast::None && static_cast<int32_t>(now - gToastUntil) >= 0)
            {
                gModel.toast = UiToast::None;
                redraw = true;
            }

            const bool healthy = sensorIsHealthy();
            if (healthy != gModel.sensorOk)
            {
                gModel.sensorOk = healthy;
                redraw = true;
            }

            const bool low = gPolicy.update(gModel.self.present, activity, now);
            if (low != powerModeIsLow())
            {
                powerModeSet(low);
                displaySetPower(!low);
                redraw = !low; // gambar ulang begitu layar menyala lagi
            }

            if (redraw && !low && gHaveSelf)
                displayDraw(gModel);

            logStack();
        }
    }
}

bool outputStart(const OutputPorts &ports)
{
    if (ports.qUi == nullptr)
        return false;
    gPorts = ports;
#if HAS_BUZZER
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, !BUZZER_ON_LEVEL);
#endif
    if (!displayBegin())
        return false;
    return xTaskCreatePinnedToCore(outputLoop, "output", 4096, nullptr, 3, nullptr, 1) == pdPASS;
}
