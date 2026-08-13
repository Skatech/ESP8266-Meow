#ifndef UpTime_h
#define UpTime_h

#include <Arduino.h>
#include "DateTime.h"

class UpTime {
public:
    UpTime(UpTime const&) = delete;
    UpTime(UpTime &&) = delete;
    UpTime& operator=(UpTime const&) = delete;
    UpTime& operator=(UpTime &&) = delete;
    UpTime() {}

    bool tryUpdateOrigin() {
        if (_origin == 0 && DateTime::now().isModern()) {
            _origin = DateTime::now() - millis() / 1000;
            return true;
        }
        return false;
    }

    bool isOriginUpdated() {
        return _origin.isModern();
    }

    const DateTime& getOrigin() const {
        return _origin;
    }

    uint32_t getUpTime() const {
        return min(DateTime::now() - _origin, (long long)UINT32_MAX);
    }

private:
    DateTime _origin;
};

UpTime UPTIME;

#endif