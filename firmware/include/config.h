// identity
#pragma once

// identitas deskmate
#define DEVICE_NAME "finpro"  // default name, max 6 char
#define DEFAULT_ROOM "room-1" // default room, max 7 char
#define ROOM_LIST {"room-1", "room-2", "room-3"}

// mesh
#define MESH_PREFIX "deskmate"
#define MESH_PASSWORD "mesh-password"
#define MESH_PORT 5555

// mqtt
#define MQTT_HOST "0.0.0.0" // need to be changed ke ip laptop
#define MQTT_PORT 1883
#define MQTT_USER "finpro15"
#define MQTT_PASS "mqtt-password"

// pomodoro
#define FOCUS_MIN 25
#define SHORT_BREAK_MIN 5
#define LONG_BREAK_MIN 15
#define SESSIONS_PER_LONG 4
#define ABSENT_TIMEOUT_S 60 // pause otomatis 60s
#define HEARTBEAT_MS 5000

// pinmap
#define PIN_BTN_1 25 // u start, pause, cont
#define PIN_BTN_2 26 // u reset
#define PIN_BTN_3 27 // u pindah room
#define PIN_LD2410_RX 16
#define PIN_LD2410_TX 17
#define PIN_BUZZER 18
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
