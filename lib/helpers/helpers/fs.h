#pragma once

#include <LittleFS.h>

bool readTextFile(const String& path, String& data);
bool writeTextFile(const String& path, const String& data, bool append = false);
