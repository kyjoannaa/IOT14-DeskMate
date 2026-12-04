#include "power_mode.h"
#include <Arduino.h>
#include <atomic>
#include "config_b.h"

namespace
{
    std::atomic<bool> gLow{false};
}

bool powerModeIsLow()
{
    return gLow.load();
}

void powerModeSet(bool low)
{
    if (gLow.exchange(low) == low)
        return; // tidak berubah
#if POWER_SCALE_CPU
    // 240 -> 80 MHz tidak mengubah clock APB (tetap 80 MHz), jadi baud UART
    // LD2410C dan I2C OLED tidak terganggu.
    setCpuFrequencyMhz(low ? POWER_CPU_LOW_MHZ : POWER_CPU_NORMAL_MHZ);
#endif
    Serial.printf("[power] mode %s, CPU %u MHz\n", low ? "HEMAT" : "NORMAL",
                  static_cast<unsigned>(getCpuFrequencyMhz()));
}
