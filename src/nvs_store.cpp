#include "nvs_store.h"
#include <Preferences.h>
#include <esp_mac.h>
#include <stdio.h>
#include <string.h>
#include "config.h"

namespace
{
    Preferences gPrefs;
    bool gOpened = false;
}

void nvsInit()
{
    gOpened = gPrefs.begin("deskmate", false);
}

void nvsLoadIdentity(char *baseName, char *room)
{
    String n(DEVICE_NAME);
    String r(DEFAULT_ROOM);
    if (gOpened)
    {
        n = gPrefs.getString("name", DEVICE_NAME);
        r = gPrefs.getString("room", DEFAULT_ROOM);
    }
    snprintf(baseName, 7, "%s", n.c_str()); // 6 char
    snprintf(room, kRoomLen, "%s", r.c_str());
}

void nvsSaveName(const char *baseName)
{
    if (!gOpened)
        return;
    char trimmed[7] = {0};
    snprintf(trimmed, sizeof(trimmed), "%s", baseName);
    gPrefs.putString("name", trimmed);
}

void nvsSaveRoom(const char *room)
{
    if (gOpened)
        gPrefs.putString("room", room);
}

void buildDisplayName(const char *baseName, char *out)
{
    uint8_t mac[6] = {0};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(out, kNameLen, "%s#%02X%02X", baseName, mac[4], mac[5]);
}
