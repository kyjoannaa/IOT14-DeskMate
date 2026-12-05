#pragma once
#include <stdint.h>
#include <cstdlib>
#include "unified_config.h"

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
    inline constexpr const char* kMeshPrefix = UNIFIED_MESH_PREFIX;
    inline constexpr uint8_t kMeshChannel = UNIFIED_MESH_CHANNEL;
    inline constexpr const char* kMeshPassword = UNIFIED_MESH_PASSWORD;
    inline constexpr uint16_t kMeshPort = UNIFIED_MESH_PORT;

    inline constexpr const char* kWifiSsid = UNIFIED_WIFI_SSID;
    inline constexpr const char* kWifiPass = UNIFIED_WIFI_PASS;

    inline constexpr const char* kMqttHost = UNIFIED_MQTT_HOST;
    inline constexpr uint16_t kMqttPort = UNIFIED_MQTT_PORT;
    inline constexpr const char* kMqttUser = UNIFIED_MQTT_USER;
    inline constexpr const char* kMqttPass = UNIFIED_MQTT_PASS;

    inline constexpr const char* kTopicCmdSub = UNIFIED_TOPIC_CMD_SUB;
    inline constexpr const char* kTopicRootStatus = UNIFIED_TOPIC_ROOT_STATUS;

    inline constexpr uint32_t kSweepIntervalMs = UNIFIED_SWEEP_INTERVAL_MS;
    inline constexpr uint32_t kPeerTimeoutMs = UNIFIED_PEER_TIMEOUT_MS;
    inline constexpr uint32_t kMqttRetryMs = UNIFIED_MQTT_RETRY_MS;
    inline constexpr size_t kRingBufferCap = UNIFIED_RING_BUFFER_CAP;
}
