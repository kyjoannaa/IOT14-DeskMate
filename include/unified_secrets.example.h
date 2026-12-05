#pragma once

// Salin file ini menjadi `include/unified_secrets.h` (di-ignore oleh Git)
// lalu isi nilai aktual satu kali. Nilai ini otomatis dipakai oleh:
//   - Bagian A (`firmware/include/config.h`: MESH_PREFIX, MESH_PASSWORD, MQTT_*, dll.)
//   - Bagian C (`include/net_config*.h`: NetCfg::kMeshPrefix, kMeshPassword, kMqtt*, dll.)

#define UNIFIED_MESH_PREFIX   "DeskmateMesh"
#define UNIFIED_MESH_PASSWORD "SET_MESH_PASSWORD"
#define UNIFIED_MESH_PORT     5555
#define UNIFIED_MESH_CHANNEL  1

#define UNIFIED_WIFI_SSID     "SET_WIFI_SSID"
#define UNIFIED_WIFI_PASS     "SET_WIFI_PASSWORD"

#define UNIFIED_MQTT_HOST     "SET_MQTT_HOST"
#define UNIFIED_MQTT_PORT     1883
#define UNIFIED_MQTT_USER     "SET_MQTT_USER"
#define UNIFIED_MQTT_PASS     "SET_MQTT_PASSWORD"
