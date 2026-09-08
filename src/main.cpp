#include <Arduino.h>
#include <Log.h>
#include <system.h>
#include <TaskScheduler.h>
#include <PerformanceCounter.h>
#include <ColorLedService.h>
#include <ButtonService.h>

#define DEVICE_TITLE "ESP8266 Litter"
#define FIRMWARE_VERSION "115"

#include "init.h"
#include "WSService.h"
#include "WebService.h"
#include "webui.h"
#include "webui-weighs.h"
#include "webui-litter.h"

// #include "ESP8266LegacyWebOTA.h"
#include "ESP8266WebUpdateOTA.h"
#include "ESP8266WebFileUpload.h"

WeightSensingService HXSRV;
WSService SOCK(81);
WebService HTTP(80);

#define HX711_SDA_PIN SDA // D2 (GPIO4)
#define HX711_SCL_PIN SCL // D1 (GPIO5)
#define PANEL_LED_PIN D5 // GPIO14
#define PANEL_LED_BRIGHTNESS 32
#define BUTTON_RESET_PIN D6 // GPIO12
#define CAT_TOILET_SENSOR_PIN D7 // GPIO13

// ESP8266LegacyWebOTA otaL(HTTP.server()); ////////////// DELLLLLLLLLLLLLLLLLLLLL
ESP8266WebUpdateOTA OTA;
ESP8266WebFileUpload OTAF;
PerformanceCounter PERF;

ColorLedService led(PANEL_LED_PIN, PANEL_LED_BRIGHTNESS);
ButtonService button(BUTTON_RESET_PIN);

void updateLedState() {
    switch (LITTER.state()) {
        case CLEAN:
            led.setColor(0x004400, 100).addColor(0x000000, 900);
            break;
        case LANDED:
            led.setColor(0x554400, 250).addColor(0x000000, 250);
            break;
        case WASTED:
            led.setColor(0xFF0000, 250).addColor(0x000000, 250);
            break;
        case WEIGHS:
            led.setColor(0x004444);
            break;
    }
    if (WiFi.status() != WL_CONNECTED)
        led.addColor(0x0000BB, 500);
}

void onConnectionStatusChangedEvent() {
    updateLedState();
}

void onButtonPressedEvent(uint8_t pin) {
    if (pin == BUTTON_RESET_PIN)
        LITTER.changeState(CLEAN);
}

void onWebSocketEvent(uint8_t addr, WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_TEXT) {
        String text = (const char*)payload;

        if (text == litterStateToString(CLEAN)) {
            LITTER.changeState(CLEAN);
        }
        else if (text == litterStateToString(WEIGHS)) {
            LITTER.changeState(WEIGHS);
        }
        else LOG.writeln(format(F("WebSocket unknown command #%hhu (%lx): \"%.16s\""),
            addr, htonl(SOCK.server().remoteIP(addr)), text.c_str()));
    }
    else if (type == WStype_CONNECTED) {
        if (LITTER.state() == WEIGHS)
            sendOrBroadcastWeight(addr);
        else LITTER.sendOrBroadcastState(addr);
    }
    else if (type == WStype_DISCONNECTED) { }
}

void setup() {
    led.begin();    
    initSerial();
    initFileSystem();
    initTimeSystem();
    initNetwork();

    HTTP.server().on(UriRegex(F("/test/color/([a-fA-F0-9]+)")), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            uint32_t color = strtoul(HTTP.server().pathArg(0).c_str(), 0, 16);
            if (color) {
                led.setColor(color);
                HTTP.sendTEXT(F("LED color: #") + HTTP.server().pathArg(0));
            }
            else {
                updateLedState();
                HTTP.sendTEXT(F("LED state restored"));
            }
        }
    });

    webui_register_litter_handlers();
    webui_register_weighs_handlers();
    webui_register_handlers();

    // otaL.init(F("/update"), F("/update.html"));
    OTA.init(F("/admin/update"), F("/webui/templates/update-device.html"));
    OTAF.init(F("/admin/update-file"), F("/webui/templates/update-file.html"));

    HTTP.setAuthData(F(AUTH_DATA));
    HTTP.begin();
    SOCK.begin(onWebSocketEvent);
    button.begin();

    beginConnect();
    HXSRV.begin(HX711_SDA_PIN, HX711_SCL_PIN, 225.6594f, 18835); // 10kg     ...1899.2210f, 117000); // 1kg
    annotateOperation(F("Loading weighs configuration"), HXSRV.load_config());
    updateLedState();
}

void loop() {
    watchConnection();
    PERF.start();
    SCHEDULER.poll();
    PERF.stop();
}
