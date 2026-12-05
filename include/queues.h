#pragma once
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "events.h"

constexpr UBaseType_t kCmdQLen = 8;
constexpr UBaseType_t kSensorQLen = 4;
constexpr UBaseType_t kTimerQLen = 8;
constexpr UBaseType_t kNetOutQLen = 16;

extern QueueHandle_t qCmd;
extern QueueHandle_t qSensor;
extern QueueHandle_t qNetOut;
extern QueueHandle_t qUi;
extern QueueHandle_t qNetStatus;

bool createQueues();
