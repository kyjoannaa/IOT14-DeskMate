#pragma once
#include "events.h"

// open deskmate namespace, called once in setup
void nvsInit();
void nvsLoadIdentity(char *baseName, char *room);
void nvsSaveName(const char *baseName); // after reset
void nvsSaveRoom(const char *room);
void buildDisplayName(const char *baseName, char *out);
