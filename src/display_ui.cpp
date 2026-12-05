// Tampilan OLED with library U8g2.
//
// Semua koordinat memakai setFontPosTop(): (x, y) = sudut KIRI ATAS teks
//
// Pembagian layar utama (tinggi 64 px):
//
//   y  0-9    HEADER   nama (kiri)                [room] (kanan, kotak terbalik)
//   y 12      garis pemisah
//   y 15-22   BARIS FASE  label fase (kiri)       titik sesi / petunjuk (kanan)
//   y 25-52   TIMER    angka besar (+ ikon 16x16 di kiri saat istirahat/jeda)
//   y 54      progress bar setipis 1 px
//   y 56-63   FOOTER   kehadiran (kiri)           jumlah teman online (kanan)
//

#include "display_ui.h"
#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include <stdio.h>
#include "config_b.h"

namespace
{
#ifdef OLED_128X32
    // OLED 0,91" 128x32 I2C (SSD1306): full buffer 512 byte RAM.
    U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, PIN_I2C_SCL, PIN_I2C_SDA);
    const uint8_t *const kFontText = u8g2_font_6x10_tf;
    const uint8_t *const kFontSmall = u8g2_font_5x7_tf;
    const uint8_t *const kFontTimer = u8g2_font_logisoso16_tn; // digit 16 px untuk tinggi 32 px
    const uint8_t *const kFontLogo = u8g2_font_helvB10_tf;
    constexpr int kW = 128;
    constexpr int kProgressY = 29;
    constexpr int kProgressH = 2;
#else
    // OLED 0,96" 128x64 I2C (SSD1306): full buffer 1 KB RAM.
    U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, PIN_I2C_SCL, PIN_I2C_SDA);

    // ---------- Font ----------
    // Ganti di sini kalau mau mencoba font lain (daftar: github.com/olikraus/u8g2/wiki/fntlistall)
    const uint8_t *const kFontText = u8g2_font_6x10_tf;        // header, label fase
    const uint8_t *const kFontSmall = u8g2_font_5x7_tf;        // footer
    const uint8_t *const kFontBold = u8g2_font_7x13B_tf;       // judul toast
    const uint8_t *const kFontTimer = u8g2_font_logisoso28_tn; // timer, digit 28 px
    const uint8_t *const kFontLogo = u8g2_font_helvB10_tf;     // tulisan Deskmate

    // ---------- Posisi (lihat diagram di atas) ----------
    constexpr int kW = 128;
    constexpr int kHeaderY = 0;
    constexpr int kLineY = 12;
    constexpr int kPhaseY = 14;
    constexpr int kTimerY = 24;
    constexpr int kProgressY = 54;
    constexpr int kProgressH = 2; // tebal garis progress
    constexpr int kFooterY = 57;
#endif

    // ---------- Ikon ----------
    // Digambar dari "ASCII art": '#' = piksel menyala, karakter lain = mati.
    // Ubah gambarnya langsung di sini; ukuran ikon mengikuti jumlah baris/kolom.
    struct Icon
    {
        uint8_t w;
        uint8_t h;
        const char *const *rows;
    };

    const char *const kPersonRows[] = { // hadir: siluet penuh
        "..###..",
        "..###..",
        "..###..",
        ".......",
        ".#####.",
        "#######",
        "#######",
    };
    const char *const kPersonOffRows[] = { // tidak hadir: siluet kosong
        "..###..",
        "..#.#..",
        "..###..",
        ".......",
        ".#####.",
        "#.....#",
        "#######",
    };
    const char *const kWarnRows[] = {
        "...#...",
        "..#.#..",
        "..#.#..",
        ".#.#.#.",
        ".#...#.",
        "#..#..#",
        "#######",
    };
    const char *const kNoLinkRows[] = {
        "#.....#",
        ".#...#.",
        "..#.#..",
        "...#...",
        "..#.#..",
        ".#...#.",
        "#.....#",
    };
    const char *const kCoffeeRows[] = {
        "....#...#...#...",
        ".....#...#...#..",
        "....#...#...#...",
        "................",
        "##############..",
        "#............###",
        "#............#.#",
        "#............#.#",
        "#............###",
        ".#..........#...",
        "..#........#....",
        "...########.....",
        "................",
        "################",
        "................",
        "................",
    };
    const char *const kPauseRows[] = {
        "................",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "..####....####..",
        "................",
    };
    const char *const kAwayRows[] = { // kursi kosong: siluet garis luar
        "......####......",
        ".....#....#.....",
        "....#......#....",
        "....#......#....",
        ".....#....#.....",
        "......####......",
        "................",
        "...##########...",
        "..#..........#..",
        ".#............#.",
        ".#............#.",
        ".#............#.",
        ".##############.",
        "................",
        "................",
        "................",
    };
    const char *const kCheckRows[] = {
        "................",
        "..............##",
        ".............###",
        "............###.",
        "...........###..",
        "..........###...",
        "##.......###....",
        "###.....###.....",
        ".###...###......",
        "..###.###.......",
        "...#####........",
        "....###.........",
        ".....#..........",
        "................",
        "................",
        "................",
    };
    const char *const kHouseRows[] = {
        ".......##.......",
        "......####......",
        ".....##..##.....",
        "....##....##....",
        "...##......##...",
        "..##........##..",
        ".##..........##.",
        "################",
        "..#..........#..",
        "..#...####...#..",
        "..#...#..#...#..",
        "..#...#..#...#..",
        "..#...#..#...#..",
        "..############..",
        "................",
        "................",
    };
    const char *const kTomatoRows[] = {
        ".......#........",
        "......##.##.....",
        "....##.##.......",
        "...#########....",
        "..###########...",
        ".###..########..",
        ".##..#########..",
        "###############.",
        "###############.",
        "###############.",
        ".#############..",
        ".#############..",
        "..###########...",
        "....#######.....",
        "................",
        "................",
    };

    constexpr Icon kIconPerson{7, 7, kPersonRows};
    constexpr Icon kIconPersonOff{7, 7, kPersonOffRows};
    constexpr Icon kIconWarn{7, 7, kWarnRows};
    constexpr Icon kIconNoLink{7, 7, kNoLinkRows};
    constexpr Icon kIconCoffee{16, 16, kCoffeeRows};
    constexpr Icon kIconPause{16, 16, kPauseRows};
    constexpr Icon kIconAway{16, 16, kAwayRows};
    constexpr Icon kIconCheck{16, 16, kCheckRows};
    constexpr Icon kIconHouse{16, 16, kHouseRows};
    constexpr Icon kIconTomato{16, 16, kTomatoRows};

    void drawIcon(int x, int y, const Icon &ic)
    {
        for (uint8_t r = 0; r < ic.h; r++)
            for (uint8_t c = 0; c < ic.w && ic.rows[r][c] != '\0'; c++)
                if (ic.rows[r][c] == '#')
                    u8g2.drawPixel(x + c, y + r);
    }

    // ---------- Helper ----------
    int textWidth(const char *s) { return u8g2.getStrWidth(s); }

    bool isBreak(UiPhase p) { return p == UiPhase::ShortBreak || p == UiPhase::LongBreak; }

#ifndef OLED_128X32
    void drawCentered(int y, const char *text)
    {
        u8g2.drawStr((kW - textWidth(text)) / 2, y, text);
    }

    const char *phaseLabel(UiPhase p)
    {
        switch (p)
        {
        case UiPhase::Idle:
            return "IDLE";
        case UiPhase::Focus:
            return "FOCUS";
        case UiPhase::ShortBreak:
            return "SHORT BREAK";
        case UiPhase::LongBreak:
            return "LONG BREAK";
        case UiPhase::PausedManual:
            return "PAUSE";
        case UiPhase::PausedAbsent:
            return "ABSENT";
        }
        return "?";
    }
#endif

    uint16_t phaseTotalSec(UiPhase p)
    {
        switch (p)
        {
        case UiPhase::ShortBreak:
            return UI_SHORT_SEC;
        case UiPhase::LongBreak:
            return UI_LONG_SEC;
        case UiPhase::Idle:
            return 0;
        default:
            return UI_FOCUS_SEC; // fokus dan jeda (jeda hanya terjadi saat fokus)
        }
    }

    void formatTime(char *out, size_t n, uint16_t sec)
    {
        snprintf(out, n, "%02u:%02u", sec / 60, sec % 60);
    }

    // ---------- Bagian layar utama ----------

    // Titik sesi: penuh = sesi yang sedang/sudah berjalan dalam siklus ini.
    void drawSessionDots(const ScreenModel &m, int rightX, int cy)
    {
        const int n = m.sessionsPerLong;
        for (int i = 0; i < n; i++)
        {
            const int cx = rightX - (n - 1 - i) * 7 - 3;
            if (i < m.session)
                u8g2.drawDisc(cx, cy, 2);
            else
                u8g2.drawCircle(cx, cy, 2);
        }
    }

    void drawProgress(const ScreenModel &m)
    {
        const uint16_t total = phaseTotalSec(m.self.phase);
        if (total == 0)
            return;
        const uint16_t rem = m.self.remSec > total ? total : m.self.remSec;
        const int filled = static_cast<int>(static_cast<uint32_t>(total - rem) * kW / total);
        // Latar: titik setinggi garis tiap 4 px. Isi: kotak penuh.
        for (int x = 0; x < kW; x += 4)
            u8g2.drawVLine(x, kProgressY, kProgressH);
        if (filled > 0)
            u8g2.drawBox(0, kProgressY, filled, kProgressH);
    }

#ifdef OLED_128X32
    const char *phaseShortLabel(UiPhase p)
    {
        switch (p)
        {
        case UiPhase::Idle:
            return "IDLE";
        case UiPhase::Focus:
            return "FOCUS";
        case UiPhase::ShortBreak:
            return "S-BRK";
        case UiPhase::LongBreak:
            return "L-BRK";
        case UiPhase::PausedManual:
            return "PAUSE";
        case UiPhase::PausedAbsent:
            return "ABSENT";
        }
        return "?";
    }

    // Layout ringkas 128x32:
    //   y  0-8   Fase (kiri) | titik sesi (tengah) | [room / preview] (kanan)
    //   y 10-26  Timer 16px (kiri) | kehadiran / hint preview (kanan atas) & teman (kanan bawah)
    //   y 29-30  Progress bar penuh
    void drawMainCompact(const ScreenModel &m)
    {
        const UiPhase p = m.self.phase;
        u8g2.setFont(kFontSmall);

        // Baris atas kiri: fase (kotak terbalik saat istirahat)
        const char *lbl = phaseShortLabel(p);
        if (isBreak(p))
        {
            const int lw = textWidth(lbl) + 4;
            u8g2.drawBox(0, 0, lw, 8);
            u8g2.setDrawColor(0);
            u8g2.drawStr(2, 1, lbl);
            u8g2.setDrawColor(1);
        }
        else
        {
            u8g2.drawStr(0, 1, lbl);
        }

        // Baris atas kanan: badge room aktif atau pratinjau
        const bool preview = m.self.previewRoom[0] != '\0';
        const char *roomText = preview ? m.self.previewRoom : m.self.room;
        const int rw = textWidth(roomText) + 4;
        if (preview)
        {
            u8g2.drawRFrame(kW - rw, 0, rw, 8, 1);
            u8g2.drawStr(kW - rw + 2, 1, roomText);
        }
        else
        {
            u8g2.drawRBox(kW - rw, 0, rw, 8, 1);
            u8g2.setDrawColor(0);
            u8g2.drawStr(kW - rw + 2, 1, roomText);
            u8g2.setDrawColor(1);
        }

        // Titik sesi di tengah atas (jika tidak sedang IDLE dan ruang cukup)
        if (p != UiPhase::Idle)
        {
            drawSessionDots(m, kW - rw - 5, 4);
        }

        // Timer besar 16 px di kiri tengah
        char t[8];
        formatTime(t, sizeof(t), p == UiPhase::Idle ? UI_FOCUS_SEC : m.self.remSec);
        u8g2.setFont(kFontTimer);
        u8g2.drawStr(0, 10, t);

        // Kanan tengah: baris 1 (hint pratinjau atau status kehadiran)
        u8g2.setFont(kFontSmall);
        if (preview)
        {
            const char *hint = "[4] set room";
            u8g2.drawStr(kW - textWidth(hint), 11, hint);
        }
        else if (!m.sensorOk)
        {
            const char *s = "sensor?";
            const int sw = textWidth(s);
            drawIcon(kW - sw - 9, 11, kIconWarn);
            u8g2.drawStr(kW - sw, 11, s);
        }
        else
        {
            const char *s = m.self.present ? "hadir" : "pergi";
            const int sw = textWidth(s);
            drawIcon(kW - sw - 9, 11, m.self.present ? kIconPerson : kIconPersonOff);
            u8g2.drawStr(kW - sw, 11, s);
        }

        // Kanan tengah: baris 2 (jumlah teman online / status mesh)
        char net[12];
        bool offline = false;
        if (!m.hasNet)
            snprintf(net, sizeof(net), "mesh..");
        else if (!m.net.meshOk)
        {
            snprintf(net, sizeof(net), "offline");
            offline = true;
        }
        else
            snprintf(net, sizeof(net), "%u teman", m.net.onlinePeers);
        const int nw = textWidth(net);
        if (offline)
        {
            drawIcon(kW - kIconNoLink.w, 20, kIconNoLink);
            u8g2.drawStr(kW - kIconNoLink.w - 2 - nw, 20, net);
        }
        else
        {
            u8g2.drawStr(kW - nw, 20, net);
        }

        drawProgress(m);
    }

    void drawToastScreen(const Icon &icon, const char *title, const char *line2)
    {
        u8g2.drawRFrame(0, 0, kW, 32, 4);
        drawIcon(6, 8, icon);
        u8g2.setFont(kFontText);
        u8g2.drawStr(28, 4, title);
        u8g2.setFont(kFontSmall);
        u8g2.drawStr(28, 19, line2);
    }
#else
    void drawHeader(const ScreenModel &m)
    {
        u8g2.setFont(kFontText);
        u8g2.drawStr(0, kHeaderY, m.self.name);

        const bool preview = m.self.previewRoom[0] != '\0';
        const char *roomText = preview ? m.self.previewRoom : m.self.room;
        const int w = textWidth(roomText) + 5;
        if (preview)
        {
            // Pratinjau ganti room: kotak garis (outline), belum dikonfirmasi.
            u8g2.drawRFrame(kW - w, kHeaderY, w, 10, 2);
            u8g2.drawStr(kW - w + 3, kHeaderY + 1, roomText);
        }
        else
        {
            // Room aktif di kotak terbalik (latar putih, teks hitam) di kanan atas.
            u8g2.drawRBox(kW - w, kHeaderY, w, 10, 2);
            u8g2.setDrawColor(0);
            u8g2.drawStr(kW - w + 3, kHeaderY + 1, roomText);
            u8g2.setDrawColor(1);
        }

        u8g2.drawHLine(0, kLineY, kW);
    }

    void drawPhaseRow(const ScreenModel &m)
    {
        const UiPhase p = m.self.phase;
        const bool inverted = isBreak(p); // istirahat: baris fase putih penuh

        if (inverted)
        {
            u8g2.drawBox(0, kPhaseY, kW, 9);
            u8g2.setDrawColor(0);
        }
        u8g2.setFont(kFontText);
        u8g2.drawStr(inverted ? 2 : 0, kPhaseY, phaseLabel(p));

        if (m.self.previewRoom[0] != '\0')
        {
            const char *hint = "[4] set room";
            u8g2.drawStr(kW - textWidth(hint), kPhaseY, hint);
        }
        else if (p == UiPhase::Idle)
        {
            const char *hint = "[1] mulai";
            u8g2.drawStr(kW - textWidth(hint), kPhaseY, hint);
        }
        else if (p == UiPhase::PausedManual)
        {
            const char *hint = "[1] lanjut";
            u8g2.drawStr(kW - textWidth(hint), kPhaseY, hint);
        }
        else
        {
            drawSessionDots(m, inverted ? kW - 2 : kW, kPhaseY + 3);
        }
        u8g2.setDrawColor(1);
    }

    void drawTimer(const ScreenModel &m)
    {
        const UiPhase p = m.self.phase;
        char t[8];
        formatTime(t, sizeof(t), p == UiPhase::Idle ? UI_FOCUS_SEC : m.self.remSec);
        u8g2.setFont(kFontTimer);
        const int tw = textWidth(t);

        const Icon *icon = nullptr;
        if (isBreak(p))
            icon = &kIconCoffee;
        else if (p == UiPhase::PausedManual)
            icon = &kIconPause;
        else if (p == UiPhase::PausedAbsent)
            icon = &kIconAway;

        if (icon == nullptr)
        {
            u8g2.drawStr((kW - tw) / 2, kTimerY, t);
            return;
        }
        // Ikon 16x16 + jarak 6 px + timer, ditengahkan bersama.
        const int x = (kW - (16 + 6 + tw)) / 2;
        drawIcon(x, kTimerY + 6, *icon);
        u8g2.drawStr(x + 16 + 6, kTimerY, t);
    }

    void drawFooter(const ScreenModel &m)
    {
        u8g2.setFont(kFontSmall);

        // Kiri: kehadiran, atau peringatan sensor.
        if (!m.sensorOk)
        {
            drawIcon(0, kFooterY, kIconWarn);
            u8g2.drawStr(10, kFooterY, "sensor?");
        }
        else
        {
            drawIcon(0, kFooterY, m.self.present ? kIconPerson : kIconPersonOff);
            u8g2.drawStr(10, kFooterY, m.self.present ? "hadir" : "pergi");
        }

        // Kanan: status mesh dan jumlah teman online.
        char net[12];
        bool offline = false;
        if (!m.hasNet)
            snprintf(net, sizeof(net), "mesh..");
        else if (!m.net.meshOk)
        {
            snprintf(net, sizeof(net), "offline");
            offline = true;
        }
        else
            snprintf(net, sizeof(net), "%u teman", m.net.onlinePeers);
        const int tw = textWidth(net);
        if (offline)
        {
            drawIcon(kW - kIconNoLink.w, kFooterY, kIconNoLink);
            u8g2.drawStr(kW - kIconNoLink.w - 2 - tw, kFooterY, net);
        }
        else
        {
            u8g2.drawStr(kW - tw, kFooterY, net);
        }
    }

    // ---------- Toast (layar penuh, 3 detik) ----------

    void drawToastScreen(const Icon &icon, const char *title, const char *line2)
    {
        u8g2.drawRFrame(0, 0, kW, 64, 5);
        drawIcon((kW - icon.w) / 2, 5, icon);
        u8g2.setFont(kFontBold);
        drawCentered(24, title);
        u8g2.setFont(kFontText);
        drawCentered(43, line2);
    }
#endif

    void drawToast(const ScreenModel &m)
    {
        char title[24];
        char line2[24];
        switch (m.toast)
        {
        case UiToast::FocusDone:
            snprintf(title, sizeof(title), "Sesi %u selesai!", m.session);
            snprintf(line2, sizeof(line2), "Istirahat %u menit", (m.self.remSec + 59) / 60);
            drawToastScreen(kIconCheck, title, line2);
            break;
        case UiToast::BreakDone:
            drawToastScreen(kIconTomato, "Waktunya fokus", "Semangat!");
            break;
        case UiToast::RoomChanged:
            snprintf(line2, sizeof(line2), "%s", m.self.room);
            drawToastScreen(kIconHouse, "Pindah room", line2);
            break;
        case UiToast::None:
            break;
        }
    }
}

bool displayBegin()
{
    u8g2.setBusClock(400000);
    if (!u8g2.begin())
        return false;
    u8g2.setFontPosTop();
    u8g2.setFontMode(1); // transparan: wajib supaya teks di kotak terbalik terbaca

    // Layar pembuka: logo tomat + "Deskmate", sampai data pertama datang.
    u8g2.clearBuffer();
#ifdef OLED_128X32
    drawIcon(8, 8, kIconTomato);
    u8g2.setFont(kFontLogo);
    u8g2.drawStr(30, 4, "Deskmate");
    u8g2.setFont(kFontSmall);
    u8g2.drawStr(30, 21, "memulai...");
#else
    u8g2.setFont(kFontLogo);
    const int tw = textWidth("Deskmate");
    const int x = (kW - (16 + 5 + tw)) / 2;
    drawIcon(x, 14, kIconTomato);
    u8g2.drawStr(x + 21, 15, "Deskmate");
    u8g2.setFont(kFontText);
    drawCentered(38, "teman belajar fokus");
    drawCentered(52, "memulai...");
#endif
    u8g2.sendBuffer();
    return true;
}

void displayDraw(const ScreenModel &m)
{
    u8g2.clearBuffer();
    if (m.toast != UiToast::None)
    {
        drawToast(m);
    }
    else
    {
#ifdef OLED_128X32
        drawMainCompact(m);
#else
        drawHeader(m);
        drawPhaseRow(m);
        drawTimer(m);
        drawProgress(m);
        drawFooter(m);
#endif
    }
    u8g2.sendBuffer();
}

void displaySetPower(bool on)
{
    u8g2.setPowerSave(on ? 0 : 1); // 1 = panel SSD1306 dimatikan, isi RAM tetap
}
