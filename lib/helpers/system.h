#pragma once

#include <Arduino.h>

void systemLED(bool flash);
[[noreturn]] void systemPANIC(const __FlashStringHelper* alert);
