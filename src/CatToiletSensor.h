#ifndef CatToiletSensor_h
#define CatToiletSensor_h

#include <Arduino.h>

void onCatToiletSensorEvent(bool activated, uint32_t mspassed);

class CatToiletSensor {
public:
    CatToiletSensor(CatToiletSensor const&) = delete;
    CatToiletSensor(CatToiletSensor &&) = delete;
    CatToiletSensor& operator=(CatToiletSensor const&) = delete;
    CatToiletSensor& operator=(CatToiletSensor &&) = delete;
    CatToiletSensor() {}

    void init(uint8_t pin) {
        pinMode(_pin = pin, INPUT_PULLUP);
    }

    void loop() {
        constexpr uint32_t DEADTIME = 2000;
        if (!digitalRead(_pin)) {
            _isrel = false;
            if (_isprs) {
                if (_isact == false && millis() - _msprs >= DEADTIME) {
                    _isact = true;
                    onCatToiletSensorEvent(true, millis() - _msprs);
                }
            }
            else {
                _msprs = millis();
                _isprs = true;
            }
        }
        else if (_isprs) {
            if (_isrel) {
                if (millis() - _msrel >= DEADTIME) {
                    if (_isact)
                        onCatToiletSensorEvent(false, _msrel - _msprs);
                    _isprs = _isact = false;
                }
            }
            else {
                _msrel = millis();
                _isrel = true;
            }
        }
    }

private:
    uint8_t _pin;
    uint32_t _msprs, _msrel;
    bool _isprs = false, _isrel = false, _isact = false;
};


CatToiletSensor TOILET;

#endif