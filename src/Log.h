#ifndef Log_h
#define Log_h

#include <Arduino.h>
#include <IPAddress.h>

#define DEFAULT_LOG_CAPACITY 1024
#define DEFAULT_FORMAT_BUFFER_SIZE 64

String ipAddressToString(const IPAddress& value, const __FlashStringHelper* unset = nullptr) {
    return value.isSet() ? value.toString() : (unset ? unset : F("0.0.0.0"));
}

uint32_t ipAddressToNumber(const IPAddress& addr) {
    uint32_t result = 0;
    for(uint8_t i = 0; i < 4; ++i)
        result = result << 8 | addr[i];
    return result;
}

uint8_t ipAddressToLength(const IPAddress& addr) {
    uint32_t n = ipAddressToNumber(addr);
    uint8_t result = 0;
    while(n << result)
        ++result;
    return result;
}

String timeSpanToString(uint32_t sec, bool full = false) {
    uint32_t frc = 24U * 3600UL;
    uint8_t div[] = { 1U, 24U, 60U, 60U };
    int ofs = 0;
    char buf[16];
    for(uint8_t i = 0; i < 4; ++i) {
        frc /= div[i];
        if (ofs > 0 || i > 1 || sec >= frc || full) {
            ofs += snprintf_P(buf + ofs, sizeof(buf) - ofs, (PGM_P)(ofs < 1 ? F("%lu") : F(":%02lu")), sec / frc);
            sec %= frc;
        }
    }
    return buf;
}

/*  https://cplusplus.com/reference/cstdio/printf  [may require build_flags = -Wl,-u,vfprintf -lprintf_flt]
- - left justify, + - force print sign, # - precede hex with 0x, include decimal point if float
* - precesion as additional argument, %.Nf - fixed point, pad with zero if integer, max characters if string, %0Ni - padded with 0
d,i - signed int, u o x X - unsigned, octal, hex, fF eE gG aA - float,double, c - char, s - string, p - void*, n - int*
hh - char, h - short, l - long, ll - long long, j - intmax_t, z - size_t, t - ptrdiff_t, L - long double */
template <size_t N = DEFAULT_FORMAT_BUFFER_SIZE> String format(const __FlashStringHelper* format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[N];
    vsnprintf_P(buffer, sizeof(buffer), (PGM_P)format, args);
    va_end(args);
    return buffer;
}

class Log {
    size_t _cap;
    String _str;

    bool __reserve(size_t len) {
        if (_cap < len) {
            return false;
        }
        size_t ava = _cap - _str.length();
        if (len > ava) {
            size_t rem = len - ava;
            while(rem < _str.length())
                if (_str[rem] == '\n')
                    break;
                else ++rem;
            _str.remove(0, rem);
        }
        _str.reserve(len + _str.length());
        return true;
    }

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
    Log(Log const&) = delete;
    Log(Log &&) = delete;
    Log& operator=(Log const&) = delete;
    Log& operator=(Log &&) = delete;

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
        return writeln(ipAddressToString(value));
    }

    template<typename T> inline Log& writeln(const T& value) {
        return writeln(String(value));
    }

    template <size_t N = DEFAULT_FORMAT_BUFFER_SIZE> Log& format(const __FlashStringHelper* format, ...) {
        va_list args;
        va_start(args, format);
        char buffer[N];
        size_t length = min((size_t)sizeof(buffer) - 1,
            (size_t)vsnprintf_P(buffer, sizeof(buffer), (PGM_P)format, args));
        va_end(args);
        return __write(buffer, length);
    }

    template <size_t N = DEFAULT_FORMAT_BUFFER_SIZE> Log& formatln(const __FlashStringHelper* format, ...) {
        va_list args;
        va_start(args, format);
        char buffer[N];
        size_t length = min((size_t)sizeof(buffer) - 1,
            (size_t)vsnprintf_P(buffer, sizeof(buffer), (PGM_P)format, args));
        va_end(args);
        return __write(buffer, length, true);
    }
};

Log LOG(1024, 512);

void turnLED(bool ison) {
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, ison ? LOW : HIGH);
}

void haltOnCriticalError(const __FlashStringHelper* message) {
    Serial.println(message);
    while (true) {
        turnLED((millis() / 100) & 0x01);
        delay(100);
    }
}

template <typename T> void annotateValue(const __FlashStringHelper* title, const T& value) {
    LOG.write(title);
    LOG.write(F(": "));
    LOG.writeln(value);
    // Serial.print(title);
    // Serial.print(": ");
    // Serial.println(value);
}

bool annotateOperation(const __FlashStringHelper* title, bool result, const char* param = nullptr) {
    LOG.write(title);
    if (param) {
        LOG.write(F(" ("));
        LOG.write(param);
        LOG.write(F(")... "));
    }
    else LOG.write(F("... "));
    LOG.writeln(result ? F("OK") : F("FAILED"));
    // Serial.print(title);
    // if (param) {
    //     Serial.print(' ');
    //     Serial.print('(');
    //     Serial.print(param);
    //     Serial.print(')');
    // }
    // Serial.print(F("... "));
    // Serial.println(result ? F("OK") : F("FAILED"));
    return result;
}

void annotateCriticalOperation(const __FlashStringHelper* title,
        const __FlashStringHelper* error, bool result, const char* param = nullptr) {
    if (!annotateOperation(title, result, param))
        haltOnCriticalError(error);
}

#endif