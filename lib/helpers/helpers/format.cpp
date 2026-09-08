#include "format.h"

#ifndef DEFAULT_FORMAT_BUFFER_SIZE
#define DEFAULT_FORMAT_BUFFER_SIZE 64
#endif

String format(const __FlashStringHelper* format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[DEFAULT_FORMAT_BUFFER_SIZE];
    size_t count = vsnprintf_P(buffer, sizeof(buffer), (PGM_P)format, args);
    va_end(args);

    if (count >= sizeof(buffer)) {
        char* hbuffer = (char*)malloc(count + 1);
        if (hbuffer) {
            Serial.print(F("allocated:"));
            Serial.println(count + 1);
            va_start(args, format);
            vsnprintf_P(hbuffer, count + 1, (PGM_P)format, args);
            va_end(args);
            String str(hbuffer);
            free(hbuffer);
            return str;
        }
    }

    return buffer;
}

String rssiToString(int8_t rssi) {
   const __FlashStringHelper* descr = rssi < -80 ? F("very weak")
        : rssi < -70 ? F("weak")
        : rssi < -60 ? F("acceptable")
        : rssi < -50 ? F("good")
        : rssi < -40 ? F("very good") : F("excellent");
    return format(F("%i dBm (%S)"), rssi, descr);
    // return String(rssi) + F(" dBm (") + descr + ')';
}


String secondsToString(uint32_t seconds, bool full) {
    uint32_t frc = 24U * 3600UL;
    uint8_t div[] = { 1U, 24U, 60U, 60U };
    int ofs = 0;
    char buf[16];
    for(uint8_t i = 0; i < 4; ++i) {
        frc /= div[i];
        if (ofs > 0 || i > 1 || seconds >= frc || full) {
            ofs += snprintf_P(buf + ofs, sizeof(buf) - ofs, (PGM_P)(ofs < 1 ? F("%lu") : F(":%02lu")), seconds / frc);
            seconds %= frc;
        }
    }
    return buf;
}