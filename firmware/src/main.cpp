#include <Arduino.h>

#include "config.h"
#include "events.h"
#include "nvs_store.h"
#include "queues.h"

#ifndef NODE_ROOT
#include "button_task.h"
#include "pomodoro_task.h"
#endif

// #include "sensor_task.h" // B
// #include "output_task.h" // B
// #include "mesh_task.h" // C, buddy & root
// #include "mqtt_task.h" // C, root

namespace
{
  void handleSerial()
  {
    if (!Serial.available())
      return;
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line.startsWith("name "))
    {
      String n = line.substring(5);
      n.trim();
      n = n.substring(0, 6);
      if (n.length() > 0)
      {
        nvsSaveName(n.c_str());
        Serial.printf("nama disimpan: %s. Tekan reset.\n", n.c_str());
      }
    }
    else if (line.startsWith("room "))
    {
      String r = line.substring(5);
      r.trim();
      r = r.substring(0, kRoomLen - 1);
      if (r.length() > 0)
      {
        nvsSaveRoom(r.c_str());
        Serial.printf("room disimpan: %s. Tekan reset.\n", r.c_str());
      }
    }
  }
}

void setup()
{
  Serial.begin(115200);
  nvsInit();

  if (!createQueues())
  {
    Serial.println("GAGAL membuat queue");
    while (true)
      delay(1000);
  }

#ifndef NODE_ROOT
  if (!pomodoroInit() || !buttonStart() || !pomodoroStart())
  {
    Serial.println("GAGAL memulai task bagian A");
    while (true)
      delay(1000);
  }
  // startSensorTask(); // B
  // startOutputTask(); // B
#endif

  // startMeshTask(); // C, buddy & root
  // startMqttTask(); // C, root
}

void loop()
{
  handleSerial();
  delay(100);
}
