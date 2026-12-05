#pragma once
// Flag mode hemat daya yang dibagi antar task Bagian B.
// outputTask yang memutuskan (lewat PowerPolicy); sensorTask membacanya
// untuk memilih periode sampling. Memakai std::atomic, jadi tidak perlu mutex.

bool powerModeIsLow();
// Ganti mode. Saat berubah, frekuensi CPU ikut diatur (jika POWER_SCALE_CPU).
void powerModeSet(bool low);
