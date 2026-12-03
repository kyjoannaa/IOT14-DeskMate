#include "queues.h"

QueueHandle_t qCmd = nullptr;
QueueHandle_t qSensor = nullptr;
QueueHandle_t qNetOut = nullptr;
QueueHandle_t qUi = nullptr;
QueueHandle_t qNetStatus = nullptr;

bool createQueues()
{
    qCmd = xQueueCreate(kCmdQLen, sizeof(CmdEvent));
    qSensor = xQueueCreate(kSensorQLen, sizeof(SensorEvent));
    qNetOut = xQueueCreate(kNetOutQLen, sizeof(NetOutEvent));
    qUi = xQueueCreate(1, sizeof(DisplayPomodoro));
    qNetStatus = xQueueCreate(1, sizeof(DisplayNetStatus));
    return qCmd != nullptr && qSensor != nullptr && qNetOut != nullptr &&
           qUi != nullptr && qNetStatus != nullptr;
}
