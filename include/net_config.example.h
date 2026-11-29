#pragma once
#include <stdint.h>
#include <cstdlib>

enum class NodeRole : uint8_t{
    Buddy = 0,
    Root = 1
};

#ifdef ROLE_ROOT
inline constexpr NodeRole kNodeRole = NodeRole::Root;
#else
inline constexpr NodeRole kNodeRole = NodeRole::Buddy;
#endif

#ifndef NODE_NAME
#define NODE_NAME "buddy1"
#endif

namespace NetCfg{
    inline constexpr const char* kMeshPrefix = "DeskmateMesh";
    inline constexpr uint8_t kMeshChannel = 1;
    inline constexpr const char* kMeshPassword = "SET_MESH_PASSWORD";
    inline constexpr uint16_t kMeshPort = 5555;

    inline constexpr const char* kWifiSsid = "SET_WIFI_SSID";
    inline constexpr const char* kWifiPass = "SET_WIFI_PASSWORD";

    inline constexpr const char* kMqttHost = "SET_MQTT_HOST";
    inline constexpr uint16_t kMqttPort = 1883;
    inline constexpr const char* kMqttUser = "SET_MQTT_USER";
    inline constexpr const char* kMqttPass = "SET_MQTT_PASSWORD";

    inline constexpr const char* kTopicCmdSub = "deskmate/cmd";

    inline constexpr uint32_t kSweepIntervalMs = 5000;
    inline constexpr uint32_t kPeerTimeoutMs = 15000;
    inline constexpr uint32_t kMqttRetryMs = 3000;
    inline constexpr size_t kRingBufferCap = 32;
}
