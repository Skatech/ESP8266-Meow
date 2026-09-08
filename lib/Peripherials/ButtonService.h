#pragma once

#include <Arduino.h>
#include <helpers/noncopyable.h>
#include <TaskScheduler.h>

void onButtonPressedEvent(uint8_t pin);

class ButtonService: Task {
    uint8_t _pin;
    bool _ispressed = false, _ischarged = false;
    unsigned long _pressedat;

protected:
    void __task_proc() {
        if (digitalRead(_pin)) {
            _ispressed = false;
        }
        else {
            if (_ispressed == false) {
                _ispressed = _ischarged = true;
                _pressedat = millis();
            }
            else if (_ischarged && millis() - _pressedat >= 100) {
                _ischarged = false;
                onButtonPressedEvent(_pin);
            }
        }
    }

public:
    NONCOPYABLE(ButtonService)
    ButtonService(uint8_t pin) : _pin(pin) {
        pinMode(_pin, INPUT_PULLUP);
    }

    bool begin() {
        return SCHEDULER.add(this);
    }
};
