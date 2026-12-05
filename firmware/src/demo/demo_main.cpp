// DEMO MANDIRI BAGIAN B.
// Menguji kriteria selesai HANYA PD Bagian B:
//   1. Event masuk ke qSensor (dicetak ke Serial Monitor).
//   2. OLED tampilin timer.
// "fakePomodoro" dan "fakeMesh" hanya pengganti pomodoroTask (Bagian A) dan meshTask (Bagian C)

#ifdef DEMO_BAGIAN_B

#include <Arduino.h>
#include <string.h>
#include "events.h"
#include "output_task.h"
#include "sensor_task.h"

namespace
{
    QueueHandle_t qSensor = nullptr;  // sensorTask -> pomodoroTask
    QueueHandle_t qUi = nullptr;      // pomodoroTask -> outputTask
    QueueHandle_t qDisplay = nullptr; // meshTask -> outputTask

    constexpr uint16_t kFocusSec = 20;
    constexpr uint16_t kShortSec = 10;
    constexpr uint16_t kLongSec = 15;
    constexpr uint16_t kAbsentSec = 10; // asli: 60 detik di Bagian A

    void fakePomodoro(void *)
    {
        DisplayPomodoro d;
        strncpy(d.name, "demo#B00B", kNameLen - 1);
        strncpy(d.room, "room-1", kRoomLen - 1);
        uint8_t done = 0;
        uint16_t idleLeft = 3; // 3 detik IDLE dulu, lalu mulai fokus
        uint16_t absentSec = 0;

        TickType_t last = xTaskGetTickCount();
        for (;;)
        {
            SensorEvent s;
            while (xQueueReceive(qSensor, &s, 0) == pdTRUE)
            {
                Serial.printf("[demo] qSensor menerima: %s\n", s.present ? "HADIR" : "PERGI");
                d.present = s.present;
            }

            // Versi mini jeda otomatis supaya mode hemat bisa dicoba.
            if (d.state == PomodoroState::Focus && !d.present)
            {
                if (++absentSec >= kAbsentSec)
                    d.state = PomodoroState::PausedAbsent;
            }
            else
            {
                absentSec = 0;
            }
            if (d.state == PomodoroState::PausedAbsent && d.present)
                d.state = PomodoroState::Focus;

            if (d.state == PomodoroState::PausedAbsent)
            {
                // timer berhenti
            }
            else if (d.state == PomodoroState::Idle)
            {
                if (idleLeft > 0 && --idleLeft == 0)
                {
                    d.state = PomodoroState::Focus;
                    d.remSec = kFocusSec;
                }
            }
            else if (d.remSec > 0 && --d.remSec == 0)
            {
                if (d.state == PomodoroState::Focus)
                {
                    done++;
                    const bool isLong = done % 4 == 0;
                    d.state = isLong ? PomodoroState::LongBreak : PomodoroState::ShortBreak;
                    d.remSec = isLong ? kLongSec : kShortSec;
                }
                else
                {
                    d.state = PomodoroState::Focus;
                    d.remSec = kFocusSec;
                }
            }
            xQueueOverwrite(qUi, &d);
            vTaskDelayUntil(&last, pdMS_TO_TICKS(1000));
        }
    }

    void fakeMesh(void *)
    {
        uint8_t peers = 0;
        for (;;)
        {
            vTaskDelay(pdMS_TO_TICKS(7000));
            peers = (peers + 1) % 4; // 0..3 teman bergantian
            DisplayNetStatus st{true, false, peers};
            xQueueOverwrite(qDisplay, &st);
        }
    }
}

void setup()
{
    Serial.begin(115200);
    delay(200);
    Serial.println("\n== Demo Bagian B: sensor, OLED, buzzer, hemat daya ==");

    qSensor = xQueueCreate(4, sizeof(SensorEvent));
    qUi = xQueueCreate(1, sizeof(DisplayPomodoro));
    qDisplay = xQueueCreate(1, sizeof(DisplayNetStatus));
    if (!qSensor || !qUi || !qDisplay)
    {
        Serial.println("GAGAL membuat queue");
        while (true)
            delay(1000);
    }

    OutputPorts out;
    out.qUi = qUi;
    out.qNet = qDisplay;
    if (!outputStart(out))
        Serial.println("GAGAL memulai outputTask (cek kabel OLED)");
    if (!sensorStart(qSensor))
        Serial.println("GAGAL memulai sensorTask");

    xTaskCreatePinnedToCore(fakePomodoro, "fakePomo", 3072, nullptr, 5, nullptr, 1);
    xTaskCreatePinnedToCore(fakeMesh, "fakeMesh", 2048, nullptr, 2, nullptr, 0);
}

void loop()
{
    vTaskDelay(pdMS_TO_TICKS(1000));
}

#endif // DEMO_BAGIAN_B
