#include "system.h"

__attribute__((weak)) void systemLED(bool flash) {
    digitalWrite(LED_BUILTIN, flash ? LOW : HIGH);
    pinMode(LED_BUILTIN, flash ? OUTPUT : INPUT);
}

__attribute__((weak)) [[noreturn]] void systemPANIC(const __FlashStringHelper* alert) {
    uint32_t counter = 0; 
    while (true) {
        systemLED(counter++ % 2);
        Serial.println(alert);
        delay(250);
    } 
}
