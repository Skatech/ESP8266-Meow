#pragma once

#include <Arduino.h>
#include <DateTime.h>
#include <helpers/noncopyable.h>
#include <annotate.h>
#include <TaskScheduler.h>

class UptimeWatcher : Task {
    DateTime _origin;

protected:

    uint16_t __task_trottle() override { return DateTime::now().isModern() ? 1U : 0U; }
    void __task_proc() {
        _origin = DateTime::now() - millis() / 1000;
        SCHEDULER.remove(this);
        annotateValue(F("Time syncronized"), _origin.toString());
    }

public:
    NONCOPYABLE(UptimeWatcher)
    UptimeWatcher() {
        SCHEDULER.add(this);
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
};

UptimeWatcher UPTIME;
