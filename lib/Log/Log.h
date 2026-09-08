#pragma once

#include <Arduino.h>
#include <IPAddress.h>
#include <helpers/noncopyable.h>

#define DEFAULT_LOG_CAPACITY 1024

class Log {
    size_t _cap;
    String _str;

    bool __reserve(size_t len);

    template <typename V> Log& __write(const V& value, uint16_t length, bool withcrlf = false) {
        if (withcrlf) {
            if (__reserve(length + 2)) {
                _str.concat(value);
                _str.concat(F("\r\n"));
            }
        }
        else if (length && __reserve(length)) {
            _str.concat(value);
        }
        return *this;
    }

public:
    NONCOPYABLE(Log)
    Log(size_t capacity, size_t reserve = SIZE_MAX) {
        _str.reserve(min(_cap = capacity, reserve));
    }

    inline const String& toString() const {
        return _str;
    }

    Log& write(const char* value) {
        return __write(value, strlen(value));
    }

    Log& writeln(const char* value) {
        return __write(value, strlen(value), true);
    }

    Log& write(const __FlashStringHelper* value) {
        return __write(value, strlen_P((PGM_P)value));
    }

    Log& writeln(const __FlashStringHelper* value) {
        return __write(value, strlen_P((PGM_P)value), true);
    }

    Log& write(const String& value) {
        return __write(value, value.length());
    }

    Log& writeln(const String& value) {
        return __write(value, value.length(), true);
    }

    template<typename T> inline Log& write(const T& value) {
        return write(String(value));
    }

    inline Log& writeln(const IPAddress& value) {
        return writeln(value.toString());
    }

    template<typename T> inline Log& writeln(const T& value) {
        return writeln(String(value));
    }
};

extern Log LOG;
