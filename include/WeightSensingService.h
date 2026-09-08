#pragma once

#include <Arduino.h>
#include <pgmspace.h>
#include <HX711.h> 
#include <helpers/noncopyable.h>
#include <helpers/fs.h>
#include <Log.h>
#include <TaskScheduler.h>

#define HX711_CONFIG_PATH "/config/hx711.cfg"
#define HX711_SAMPLE_LINE 10

void onWeightChangedEvent(float weight, float disperse);

class WeightSensingService: public Task {
    HX711 _hx;
    float _weight = 0;
    float _samples[HX711_SAMPLE_LINE] = {0};
    uint8_t _position = 0;

protected:
    uint16_t __task_trottle() override {
        return _hx.is_ready() ? 1U : 0U;
    }
    
    void __task_proc() {
        if (_hx.is_ready()) {
            _samples[_position++] = _hx.get_units();
            if (_position >= HX711_SAMPLE_LINE) {
                _position = 0;
            }
            float val, min, max, sum;
            for (uint8_t i = 0; i < HX711_SAMPLE_LINE; ++i) {
                val = _samples[i];
                if (i) {
                    min = std::min(min, val);
                    max = std::max(max, val);
                    sum += val;
                }
                else min = max = sum = val;
            }
            onWeightChangedEvent(_weight = sum / HX711_SAMPLE_LINE, max - min);
        }
    }

public:
    NONCOPYABLE(WeightSensingService)
    WeightSensingService() {}
    HX711& driver() { return _hx; }
    float weight() { return _weight; }

    void set_zero() {
        _hx.set_offset((long)round(_weight * _hx.get_scale() + _hx.get_offset()));
    }

    void set_trim(float expected) {
        _hx.set_scale(_hx.get_scale() / (expected / _weight));
    }

    void begin(uint8_t sda, uint8_t scl, float scale = 1.0f, long offset = 0L) {
        _hx.set_offset(offset);
        _hx.set_scale(scale);
        _hx.begin(sda, scl);
        SCHEDULER.add(this);
    }

    bool load_config() {
        long offset; float scale; String text;
        if (readTextFile(F(HX711_CONFIG_PATH), text)) {
            if (sscanf(text.c_str(),
                    String(F("offset: %li, scale: %f")).c_str(), &offset, &scale) == 2) {
                _hx.set_offset(offset);
                _hx.set_scale(scale);
                return true;
            }
        }
        return false;
    }

    bool save_config() {
        return writeTextFile(F(HX711_CONFIG_PATH),
            format(F("offset: %li, scale: %f"), _hx.get_offset(), _hx.get_scale()));
    }
};
