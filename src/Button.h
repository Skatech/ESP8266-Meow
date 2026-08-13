#ifndef Button_h
#define Button_h

#include <Arduino.h>

void onButtonPressedEvent(uint8_t pin);

class Button {    
public:
    Button(Button const&) = delete;
    Button(Button &&) = delete;
    Button& operator=(Button const&) = delete;
    Button& operator=(Button &&) = delete;

    Button(uint8_t pin) : _pin(pin) {
        pinMode(_pin, INPUT_PULLUP);
    }

    void loop() {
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

private:
    uint8_t _pin;
    bool _ispressed = false, _ischarged = false;
    unsigned long _pressedat;
};


#endif