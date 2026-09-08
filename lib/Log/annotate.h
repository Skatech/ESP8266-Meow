#pragma once

#include <Arduino.h>

template <typename T> void annotateValue(const __FlashStringHelper* title, const T& value) {
    LOG.write(title); LOG.write(F(": ")); LOG.writeln(value);
}
bool annotateOperation(const __FlashStringHelper* title, bool result, const char* param = nullptr);
void annotateCriticalOperation(const __FlashStringHelper* title,
        const __FlashStringHelper* error, bool result, const char* param = nullptr);