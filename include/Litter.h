#pragma once

#include <Arduino.h>
#include <DateTime.h>
#include <helpers/noncopyable.h>
#include <helpers/format.h>
#include "WSService.h"
#include "LitterHistory.h"

void updateLedState();
extern WSService SOCK;

enum LitterState { CLEAN, LANDED, WASTED, WEIGHS };

const __FlashStringHelper* litterStateToString(LitterState state) {
    return state == CLEAN ? F("CLEAN") : state == LANDED
        ? F("LANDED") : state == WASTED ? F("WASTED") : F("WEIGHS");
}

class Litter {
    LitterState _state = CLEAN;
    DateTime _time;
    LitterHistory _history;

public:
    NONCOPYABLE(Litter)
    Litter() {}

    inline LitterState state() {
        return _state;
    }

    inline String historyReport() {
        return _history.report();
    }

    void sendOrBroadcastState(uint8_t addr = 0xFF) {
        String data = litterStateToString(_state);
        if (_state == LANDED || _state == WASTED)
            data += ' ' + String(DateTime::now() - _time.toSecondsSinceEpoch());
        SOCK.sendOrBroadcast(data, addr);
    }

    bool changeState(LitterState newstate, uint32_t mspassed = 0, float wlanded = 0, float wwasted = 0) {
        if (_state == CLEAN && newstate == LANDED) {
        }
        else if (_state == LANDED && newstate == WASTED) {
            if (wwasted > 25.0f)
                _history.waste(mspassed, wlanded, wwasted);
            else newstate = CLEAN;
        }
        else if (_state == WASTED && newstate == CLEAN) {
            _history.clean();
        }
        else if (_state == CLEAN && newstate == WEIGHS) {
        }
        else if (_state == WEIGHS && newstate == CLEAN) {
        }
        else if (_state == newstate || newstate == WEIGHS) {
            return false;
        }
        else {
            LOG.writeln(format(F("Invalid litter state order: %u -> %u"), _state, newstate));
            return false;
        }
        _state = newstate;
        _time = DateTime::now() - (mspassed + 500) / 1000;
        updateLedState();
        sendOrBroadcastState();
        return true;
    }
};
