#include "button_task.h"
#include <Arduino.h>
#include "config.h"
#include "events.h"
#include "queues.h"

namespace
{
    constexpr uint8_t kNumButtons = 3;
    const uint8_t kPins[kNumButtons] = {PIN_BTN_1, PIN_BTN_2, PIN_BTN_3};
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

    bool pressed(uint8_t idx) { return digitalRead(kPins[idx]) == LOW; } // pull up

    void sendCmd(CmdType cmd)
    {
        CmdEvent e;
        e.cmd = cmd;
        xQueueSend(qCmd, &e, 0);
    }

    void onShortPress(uint8_t idx)
    {
        if (idx == 0)
            sendCmd(CmdType::Toggle);
        if (idx == 2)
            sendCmd(CmdType::RoomNext);
    }
    void onLongPress(uint8_t idx)
    {
        if (idx == 1)
            sendCmd(CmdType::Reset);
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
