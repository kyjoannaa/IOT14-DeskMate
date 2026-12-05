#pragma once
// Membaca SelfView (snapshot dari pomodoroTask) dan menurunkan informasi
// yang tidak dikirim Bagian A: kapan buzzer bunyi, nomor sesi (1-4),
// pindah room, dan apakah ada aktivitas (untuk mode hemat).

#include <stdint.h>
#include "b_types.h"
#include "beep_player.h"

struct UiChange
{
    bool stateChanged = false; // fase Pomodoro berubah
    bool otherChanged = false; // nama atau room berubah
    bool roomChanged = false;  // room berubah (bukan snapshot pertama)
    Beep beep = Beep::None;
};

class UiTracker
{
public:
    explicit UiTracker(uint8_t sessionsPerLong)
        : perLong_(sessionsPerLong > 0 ? sessionsPerLong : 4) {}

    UiChange update(const SelfView &v);

    // 0 saat IDLE; selain itu nomor sesi dalam siklus (1..sessionsPerLong).
    // Saat istirahat, yang ditampilkan nomor sesi yang baru selesai.
    uint8_t sessionNumber() const;

private:
    static bool isBreak(UiPhase p);

    uint8_t perLong_;
    bool hasPrev_ = false;
    UiPhase phase_ = UiPhase::Idle;
    char name_[kUiNameLen] = {0};
    char room_[kUiRoomLen] = {0};
    char previewRoom_[kUiRoomLen] = {0};
    uint16_t completed_ = 0; // sesi fokus selesai sejak reset terakhir
};
