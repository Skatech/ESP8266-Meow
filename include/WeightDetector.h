#pragma once

#include <Arduino.h>
#include <helpers/noncopyable.h>

void onWeightDetectorEvent(bool activated, uint32_t mspassed, float wlanded, float wwasted);

class WeightDetector {
    uint8_t _pin;
    uint32_t _msprs, _msrel;
    bool _isprs = false, _isrel = false, _isact = false;
    float _wclean, _wlanded, _wwasted, _disperse = 1000;

public:
    NONCOPYABLE(WeightDetector)
    WeightDetector() {}

    void update(float weight, float disperse) {
        constexpr uint32_t DEADTIME = 2000;
        if (weight >= _wclean + 1000) {
            _isrel = false;
            if (_disperse >= disperse) {
                _disperse = disperse;
                _wlanded = weight;
            }
            if (_isprs) {
                if (_isact == false && millis() - _msprs >= DEADTIME) {
                    _isact = true;
                    onWeightDetectorEvent(true, millis() - _msprs, 0, 0);
                }
            }
            else {
                _msprs = millis();
                _isprs = true;
            }
        }
        else if (_isprs) {
            if (_isrel && disperse < 2.0f) {
                _wwasted = weight;
                if (millis() - _msrel >= DEADTIME) {
                    if (_isact) {
                         _isact = false;
                        onWeightDetectorEvent(false, _msrel - _msprs,
                            _wlanded - _wclean, _wwasted - _wclean);
                        LOG.writeln(format(F("LANDED: %.1f - %.1f = %.1f (%.1f)"),
                            _wlanded, _wclean, _wlanded - _wclean, _disperse));
                        LOG.writeln(format(F("WASTED: %.1f - %.1f = %.1f"),
                            _wwasted, _wclean, _wwasted - _wclean));
                    }
                    _isprs = false;
                }
            }
            else {
                _msrel = millis();
                _isrel = true;
            }
        }
        else if(disperse < 2.0f)
             _wclean = weight;
    }
};
