#pragma once

// setup order
// 1. createQueue
// 2. pomodoroInit
// 3. buttonStart
// 4. pomodoroStart

bool pomodoroInit(); // read nvs, create queue, set absent, tick, and heartbeat timer
bool pomodoroStart(); // start pomodoroLoop as FreeRTOS task
