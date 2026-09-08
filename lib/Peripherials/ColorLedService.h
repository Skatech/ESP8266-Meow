#pragma once

#include <Arduino.h>
#include <Adafruit_NeoPixel.h> 
#include <helpers/noncopyable.h>
#include <TaskScheduler.h>

#define LED_MAX_TINGES 4

struct ColorTinge {
    uint32_t color; uint32_t mills;
};

class ColorLedService: public Task {
    Adafruit_NeoPixel _strip;
    ColorTinge _ticks[LED_MAX_TINGES];
    uint8_t _count = 0;

protected:
    void __task_proc() {
        uint32_t color = 0x000000;
        if (_count > 1) {
            uint32_t mills = millis() % _ticks[_count - 1].mills;
            for (uint8_t i = 0; i < _count; ++i) {
                if (mills < _ticks[i].mills) {
                    color = _ticks[i].color;
                    break;
                }
            }
        }
        else if (_count > 0)
            color = _ticks[0].color;

        if (color != _strip.getPixelColor(0)) {
            _strip.setPixelColor(0, color);
            _strip.show();
        }
    }

public:
    NONCOPYABLE(ColorLedService)
    ColorLedService(int16_t pin, uint8_t brightness = 32) : _strip(1, -1, NEO_GRB + NEO_KHZ800) {
        _strip.setPin(pin);
        _strip.setBrightness(brightness);
    }

    void begin() {
        _strip.begin();
        _strip.setPixelColor(0, 0x000000);
        _strip.show();
        SCHEDULER.add(this);
    }

    ColorLedService& addColor(uint32_t color, uint16_t mills = 1000) {
        constexpr uint8_t maxsize = sizeof(_ticks) / sizeof(ColorTinge) - 1;
        if (_count < maxsize) {
            _ticks[_count].color = color;
            _ticks[_count].mills = mills;
            if (_count > 0)
                _ticks[_count].mills += _ticks[_count - 1].mills;
            _count++;
        }
        return *this;
    }

    ColorLedService& setColor(uint32_t color, uint16_t mills = 1000) {
        _count = 0;
        return addColor(color, mills);
    }
};
