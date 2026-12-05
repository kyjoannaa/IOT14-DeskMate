// pomodoro logic test
#include <unity.h>
#include "pomodoro_fsm.h"

namespace
{
    const char *const kRooms[] = {"room-1", "room-2", "room-3"};

    FsmConfig testConfig()
    {
        FsmConfig c;
        c.focusSec = 3;
        c.shortBreakSec = 2;
        c.longBreakSec = 4;
        c.sessionsPerLong = 2;
        c.rooms = kRooms;
        c.roomCount = 3;
        return c;
    }

    FsmResult tickUntilChange(PomodoroFsm &f)
    {
        FsmResult r;
        for (int i = 0; i < 10; i++)
        {
            r = f.onTick();
            if (r.stateChanged)
                break;
        }
        return r;
    }
}

void setUp(void) {}
void tearDown(void) {}

void test_toggle_dari_idle_mulai_fokus(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    FsmResult r = f.onCommand(CmdType::Toggle);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::Focus);
    TEST_ASSERT_TRUE(r.stateChanged);
    TEST_ASSERT_EQUAL_UINT16(3, f.remSec());
}

void test_mulai_tanpa_kehadiran_menyalakan_timer_absen(void)
{
    PomodoroFsm f(testConfig());
    FsmResult r = f.onCommand(CmdType::Start);
    TEST_ASSERT_TRUE(r.armAbsentTimer);
}

void test_toggle_jeda_dan_lanjut_manual(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Toggle);
    f.onCommand(CmdType::Toggle);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::PausedManual);
    f.onCommand(CmdType::Toggle);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::Focus);
}

void test_tidak_hadir_sampai_timeout_menjadi_jeda_absen(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);
    f.onTick();
    FsmResult r = f.onPresence(false);
    TEST_ASSERT_TRUE(r.armAbsentTimer);
    r = f.onAbsentTimeout();
    TEST_ASSERT_TRUE(f.state() == PomodoroState::PausedAbsent);
    TEST_ASSERT_TRUE(r.stateChanged);
    TEST_ASSERT_EQUAL_UINT16(2, f.remSec());
}

void test_hadir_lagi_melanjutkan_otomatis(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);
    f.onTick();
    f.onPresence(false);
    f.onAbsentTimeout();
    FsmResult r = f.onPresence(true);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::Focus);
    TEST_ASSERT_FALSE(r.armAbsentTimer);
    TEST_ASSERT_EQUAL_UINT16(2, f.remSec());
}

void test_timeout_basi_diabaikan_saat_sudah_hadir(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);
    f.onAbsentTimeout();
    TEST_ASSERT_TRUE(f.state() == PomodoroState::Focus);
}

void test_jeda_manual_tidak_lanjut_saat_hadir(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);
    f.onCommand(CmdType::Pause);
    f.onPresence(false);
    f.onPresence(true);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::PausedManual);
}

void test_siklus_sesi_dan_istirahat_panjang(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);

    FsmResult r = tickUntilChange(f);
    TEST_ASSERT_TRUE(r.sessionDone);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::ShortBreak);

    tickUntilChange(f);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::Focus);

    r = tickUntilChange(f);
    TEST_ASSERT_TRUE(r.sessionDone);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::LongBreak);
    TEST_ASSERT_EQUAL_UINT16(4, f.remSec());
    TEST_ASSERT_EQUAL_UINT8(2, f.sessionCount());
}

void test_jeda_tidak_berlaku_saat_istirahat(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);
    tickUntilChange(f);
    f.onCommand(CmdType::Pause);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::ShortBreak);
}

void test_reset_dari_mana_saja_kembali_idle(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);
    tickUntilChange(f);
    FsmResult r = f.onCommand(CmdType::Reset);
    TEST_ASSERT_TRUE(f.state() == PomodoroState::Idle);
    TEST_ASSERT_TRUE(r.stateChanged);
    TEST_ASSERT_EQUAL_UINT8(0, f.sessionCount());
}

void test_ganti_room_hanya_saat_idle_atau_jeda(void)
{
    PomodoroFsm f(testConfig());
    f.onPresence(true);
    f.onCommand(CmdType::Start);
    FsmResult r = f.onCommand(CmdType::SetRoom, "room-2");
    TEST_ASSERT_FALSE(r.roomChanged);
    TEST_ASSERT_EQUAL_STRING("room-1", f.room());

    f.onCommand(CmdType::Pause);
    r = f.onCommand(CmdType::SetRoom, "room-2");
    TEST_ASSERT_TRUE(r.roomChanged);
    TEST_ASSERT_EQUAL_STRING("room-2", f.room());
}

void test_pratinjau_room_next_prev_dan_konfirmasi(void)
{
    PomodoroFsm f(testConfig());
    // Tombol 3 (Next): pratinjau dulu, belum mengubah room aktif
    FsmResult r = f.onCommand(CmdType::RoomNext);
    TEST_ASSERT_FALSE(r.roomChanged);
    TEST_ASSERT_TRUE(f.hasRoomPreview());
    TEST_ASSERT_EQUAL_STRING("room-1", f.room());
    TEST_ASSERT_EQUAL_STRING("room-2", f.previewRoom());

    // Tombol 3 lagi -> room-3
    f.onCommand(CmdType::RoomNext);
    TEST_ASSERT_EQUAL_STRING("room-3", f.previewRoom());

    // Tombol 4 (Prev) -> kembali ke room-2
    f.onCommand(CmdType::RoomPrev);
    TEST_ASSERT_EQUAL_STRING("room-2", f.previewRoom());

    // Tahan 2 detik -> konfirmasi
    r = f.onCommand(CmdType::RoomConfirm);
    TEST_ASSERT_TRUE(r.roomChanged);
    TEST_ASSERT_FALSE(f.hasRoomPreview());
    TEST_ASSERT_EQUAL_STRING("room-2", f.room());

    // Tombol 4 dari room-2 -> pratinjau room-1, lalu mulai sesi -> pratinjau batal
    f.onCommand(CmdType::RoomPrev);
    TEST_ASSERT_EQUAL_STRING("room-1", f.previewRoom());
    f.onCommand(CmdType::Start);
    TEST_ASSERT_FALSE(f.hasRoomPreview());
    TEST_ASSERT_EQUAL_STRING("room-2", f.room());
}

void test_restore_room_tidak_mengubah_state(void)
{
    PomodoroFsm f(testConfig());
    f.restoreRoom("room-3");
    TEST_ASSERT_EQUAL_STRING("room-3", f.room());
    TEST_ASSERT_TRUE(f.state() == PomodoroState::Idle);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_toggle_dari_idle_mulai_fokus);
    RUN_TEST(test_mulai_tanpa_kehadiran_menyalakan_timer_absen);
    RUN_TEST(test_toggle_jeda_dan_lanjut_manual);
    RUN_TEST(test_tidak_hadir_sampai_timeout_menjadi_jeda_absen);
    RUN_TEST(test_hadir_lagi_melanjutkan_otomatis);
    RUN_TEST(test_timeout_basi_diabaikan_saat_sudah_hadir);
    RUN_TEST(test_jeda_manual_tidak_lanjut_saat_hadir);
    RUN_TEST(test_siklus_sesi_dan_istirahat_panjang);
    RUN_TEST(test_jeda_tidak_berlaku_saat_istirahat);
    RUN_TEST(test_reset_dari_mana_saja_kembali_idle);
    RUN_TEST(test_ganti_room_hanya_saat_idle_atau_jeda);
    RUN_TEST(test_pratinjau_room_next_prev_dan_konfirmasi);
    RUN_TEST(test_restore_room_tidak_mengubah_state);
    return UNITY_END();
}
