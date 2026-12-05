#include "button_task.h"
#include <Arduino.h>
#include "config.h"
#include "events.h"
#include "queues.h"

namespace
{
    constexpr uint8_t kNumButtons = 4;
    const uint8_t kPins[kNumButtons] = {PIN_BTN_1, PIN_BTN_2, PIN_BTN_3, PIN_BTN_4};
    constexpr uint32_t kDebounceMs = 30;
    constexpr uint32_t kLongPressMs = 2000;

    SemaphoreHandle_t gBtnSem = nullptr;

    void IRAM_ATTR onEdge()
    {
        BaseType_t woken = pdFALSE;
        xSemaphoreGiveFromISR(gBtnSem, &woken);
        if (woken == pdTRUE)
            portYIELD_FROM_ISR();
    }

    bool pressed(uint8_t idx) { return digitalRead(kPins[idx]) == LOW; } // INPUT_PULLUP

    void sendCmd(CmdType cmd)
    {
        CmdEvent e;
        e.cmd = cmd;
        xQueueSend(qCmd, &e, 0);
    }

    void onShortPress(uint8_t idx)
    {
        if (idx == 0)
            sendCmd(CmdType::Toggle);      // Tombol 1: mulai / jeda / lanjut
        else if (idx == 2)
            sendCmd(CmdType::RoomNext);    // Tombol 3: pratinjau room berikutnya
        else if (idx == 3)
            sendCmd(CmdType::RoomConfirm); // Tombol 4: set room / konfirmasi pindah room
    }

    void onLongPress(uint8_t idx)
    {
        if (idx == 1)
            sendCmd(CmdType::Reset);       // Tombol 2 tahan 2 detik: reset
        else if (idx == 2 || idx == 3)
            sendCmd(CmdType::RoomConfirm); // Tombol 3/4 tahan 2 detik: konfirmasi pindah room
    }

    void serviceButton(uint8_t idx)
    {
        vTaskDelay(pdMS_TO_TICKS(kDebounceMs));
        if (!pressed(idx))
            return;

        const TickType_t start = xTaskGetTickCount();
        bool longFired = false;
        while (pressed(idx))
        {
            if (!longFired && (xTaskGetTickCount() - start) >= pdMS_TO_TICKS(kLongPressMs))
            {
                longFired = true;
                onLongPress(idx);
            }
            vTaskDelay(pdMS_TO_TICKS(10));
        }
        vTaskDelay(pdMS_TO_TICKS(kDebounceMs));
        Serial.printf("[btn] Tombol %u (GPIO %u) %s\n", idx + 1, kPins[idx],
                      longFired ? "tekan lama" : "tekan singkat");
        if (!longFired)
            onShortPress(idx);
    }

    void buttonLoop(void *)
    {
        for (;;)
        {
            xSemaphoreTake(gBtnSem, portMAX_DELAY);
            for (uint8_t i = 0; i < kNumButtons; i++)
            {
                if (pressed(i))
                    serviceButton(i);
            }
        }
    }
}

bool buttonStart()
{
    gBtnSem = xSemaphoreCreateBinary();
    if (gBtnSem == nullptr)
        return false;
    for (uint8_t i = 0; i < kNumButtons; i++)
    {
        pinMode(kPins[i], INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(kPins[i]), onEdge, FALLING);
    }
    return xTaskCreatePinnedToCore(buttonLoop, "button", 4096, nullptr, 6, nullptr, 1) == pdPASS;
}
