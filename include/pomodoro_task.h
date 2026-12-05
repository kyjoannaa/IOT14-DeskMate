#pragma once

// setup order (Buddy):
// 1. createQueues()
// 2. pomodoroInit()
// 3. buttonStart()
// 4. pomodoroStart()

bool pomodoroInit();            // baca NVS, buat timer & queue set
bool pomodoroStart();           // jalankan pomodoroLoop sebagai task FreeRTOS
const char *pomodoroDisplayName(); // "<name>#<4-hex-MAC>" hasil NVS (valid setelah pomodoroInit)
const char *pomodoroCurrentRoom(); // room aktif saat ini (valid setelah pomodoroInit)
