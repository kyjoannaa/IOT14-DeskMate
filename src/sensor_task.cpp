#include "sensor_task.h"
#include <Arduino.h>
#include <atomic>
#include "b_bridge.h"
#include "config_b.h"
#include "ld2410.h"
#include "power_mode.h"
#include "presence_filter.h"

namespace
{
    HardwareSerial &radar = Serial2;
    QueueHandle_t gQSensor = nullptr;
    Ld2410Parser gParser;
    PresenceFilter gFilter(PRESENCE_ON_MS, PRESENCE_OFF_MS);
    std::atomic<bool> gHealthy{true};
    std::atomic<bool> gDiagOnce{false};
    std::atomic<bool> gStream{false};
    uint32_t gGoodFrames = 0; // hanya ditulis/dibaca oleh sensorTask

    // Satu baris status radar untuk membandingkan board/kabel/suplai.
    // frames = frame valid di periode ini (normal ~5-10 per 500 ms),
    // bad = total frame rusak (naik terus = kabel/baud/suplai bermasalah).
    void printDiag(uint32_t frames, uint32_t bytes, bool raw)
    {
        const Ld2410Report &r = gParser.report();
        Serial.printf("[radar] frames=%u bytes=%u total_ok=%u bad=%u | state=%u gerak=%ucm(e%u) "
                      "diam=%ucm(e%u) | dalam %ucm=%d stabil=%s sehat=%d\n",
                      static_cast<unsigned>(frames), static_cast<unsigned>(bytes),
                      static_cast<unsigned>(gGoodFrames),
                      static_cast<unsigned>(gParser.badFrames()), r.targetState, r.movingCm,
                      r.movingEnergy, r.stationaryCm, r.stationaryEnergy,
                      static_cast<unsigned>(PRESENCE_MAX_CM), raw,
                      gFilter.present() ? "HADIR" : "PERGI", gHealthy.load());
    }

    void sendPresence(bool present)
    {
        // Tunggu sebentar saja supaya sensorTask tidak macet kalau queue penuh.
        if (!bridgeSendPresence(gQSensor, present, pdMS_TO_TICKS(50)))
            Serial.println("[sensor] qSensor penuh, event dibuang");
    }

    void logStack()
    {
#if DEBUG_STACK
        static uint32_t last = 0;
        if (millis() - last >= 30000)
        {
            last = millis();
            Serial.printf("[stack] sensorTask sisa minimum %u byte\n",
                          static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
        }
#endif
    }

    void sensorLoop(void *)
    {
        TickType_t lastWake = xTaskGetTickCount();
        for (;;)
        {
            // Sensor terus mengirim frame. Habiskan isi buffer; frame valid
            // terakhir adalah yang paling baru.
            bool gotFrame = false;
            uint32_t frames = 0;
            uint32_t bytes = 0;
            while (radar.available() > 0)
            {
                bytes++;
                if (gParser.feed(static_cast<uint8_t>(radar.read())))
                {
                    gotFrame = true;
                    frames++;
                }
            }
            gGoodFrames += frames;
            bool raw = false;

            if (gotFrame)
            {
                if (!gHealthy.exchange(true))
                    Serial.println("[sensor] LD2410C terbaca lagi");
                const Ld2410Report &r = gParser.report();
                raw = ld2410TargetWithin(r, PRESENCE_MAX_CM);
#if SENSOR_DEBUG
                Serial.printf("[sensor] state=%u gerak=%ucm(%u) diam=%ucm(%u) raw=%d stabil=%d\n",
                              r.targetState, r.movingCm, r.movingEnergy, r.stationaryCm,
                              r.stationaryEnergy, raw, gFilter.present());
#endif
                if (gFilter.update(raw, millis()))
                    sendPresence(gFilter.present());
            }
            else if (gHealthy.exchange(false))
            {
                // Status kehadiran terakhir dipertahankan; jangan kirim "pergi" palsu.
                Serial.println("[sensor] tidak ada frame LD2410C. Cek kabel TX/RX, suplai 5V, baud.");
            }

            if (gDiagOnce.exchange(false) || gStream.load())
                printDiag(frames, bytes, raw);

            logStack();
            const uint32_t period = powerModeIsLow() ? SENSOR_PERIOD_LOW_MS : SENSOR_PERIOD_MS;
            vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(period));
        }
    }
}

bool sensorStart(QueueHandle_t qSensor)
{
    if (qSensor == nullptr)
        return false;
    gQSensor = qSensor;
    radar.setRxBufferSize(LD2410_RX_BUF); // harus sebelum begin()
    radar.begin(LD2410_BAUD, SERIAL_8N1, PIN_LD2410_RX, PIN_LD2410_TX);
    return xTaskCreatePinnedToCore(sensorLoop, "sensor", 3072, nullptr, 4, nullptr, 1) == pdPASS;
}

bool sensorIsHealthy()
{
    return gHealthy.load();
}

void sensorRequestDiag()
{
    gDiagOnce.store(true);
}

void sensorSetStream(bool on)
{
    gStream.store(on);
}
