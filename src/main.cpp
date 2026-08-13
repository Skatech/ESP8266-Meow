#include <Arduino.h>
#include <LittleFS.h>

#include <SerialCommand.h>
#include <DateTime.h>
#include <SNTPControl.h>
#include <UpTime.h>

#define DEVICE_TITLE "ESP8266 - MEOW\n========================"
#define FIRMWARE_VERSION "54"

#include "Led.h"
#include "Log.h"
#include "BasicAuth.h"
#include "network.h"
#include "webui.h"
#include "ESP8266WebUpdateOTA.h"
#include "CatToiletSensor.h"
#include "Button.h"
#include "History.h"

#define CAT_TOILET_SENSOR_PIN D7 // GPIO13
#define BUTTON_RESET_PIN D6 // GPIO12
#define PANEL_LED_PIN D5 // GPIO14
#define PANEL_LED_BRIGHTNESS 32

// extern WebSocketsServer wsServer;
// extern ESP8266WebServer webServer;
ESP8266WebUpdateOTA update(webServer);
ESP8266WebUpdateOTA2 update2;

SerialCommand scmd(64);
Button button(BUTTON_RESET_PIN);

enum ToiletState { CLEAN, LANDED, WASTED };
ToiletState toiletstate = CLEAN;
DateTime toilettime;
History history;

void sendOrBroadcastToiletStatus(uint8_t addr = 0xFF) {
    if (toiletstate == WASTED) {
        webSocketSendOrBroadcastText(String(F("WASTED "))
            + (DateTime::now() -  toilettime.toSecondsSinceEpoch()), addr);
    }
    else if (toiletstate == LANDED) {
        webSocketSendOrBroadcastText(String(F("LANDED "))
            + (DateTime::now() -  toilettime.toSecondsSinceEpoch()), addr);
    }
    else webSocketSendOrBroadcastText(F("CLEAN"), addr);
}

void updateLedState() {
    if (toiletstate == WASTED) {
        LED.setColor(0xFF0000, 250).addColor(0x000000, 250);
    }
    else if (toiletstate == LANDED) {
        LED.setColor(0x554400, 250).addColor(0x000000, 250);
    }
    else LED.setColor(0x004400, 100).addColor(0x000000, 900);

    if (WiFi.status() != WL_CONNECTED) {
        LED.addColor(0x0000BB, 500);
    }
}

void updateToiletStatus(ToiletState state, uint32_t mspassed = 0) {
    if (toiletstate == CLEAN && state == LANDED) {
    }
    else if (toiletstate == LANDED && state == WASTED) {
        history.waste(mspassed);
    }
    else if (toiletstate == WASTED && state == CLEAN) {
        history.clean();
    }
    else {
        LOG.formatln(F("Invalid toilet state order: %u -> %u"), toiletstate, state);
        return;
    }    
    toiletstate = state;
    toilettime = DateTime::now() - (mspassed + 500) / 1000;
    updateLedState();
    sendOrBroadcastToiletStatus();
}

void onConnectionStatusChangedEvent() {
    updateLedState();
}

void onButtonPressedEvent(uint8_t pin) {
    if (pin == BUTTON_RESET_PIN)
        updateToiletStatus(CLEAN);
}

void onCatToiletSensorEvent(bool activated, uint32_t mspassed) {
    updateToiletStatus(activated ? LANDED : WASTED, mspassed);
}

void onWebSocketEvent(uint8_t addr, WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
        sendOrBroadcastToiletStatus(addr);
        wsClientsPings[addr] = true;
    }
    else if (type == WStype_TEXT) {
        String text = (const char*)payload;
        if (text == F("PING")) {
            webSocketSendOrBroadcastText(F("PONG"), addr);
            wsClientsPings[addr] = true;
        }
        else if (text == F("CLEAN")) {
            updateToiletStatus(CLEAN);
        }
        else if (text == F("LANDED")) {
            updateToiletStatus(LANDED);
        }
        else if (text == F("WASTED")) {
            updateToiletStatus(WASTED);
        }
        else LOG.formatln(F("WebSocket unknown command #%hhu (%lx): \"%.16s\""),
            addr, ipAddressToNumber(wsServer.remoteIP(addr)), text.c_str());
    }
    else if (type == WStype_DISCONNECTED) {
    }
    else if (type == WStype_PING || type == WStype_PONG) {
    }
    else LOG.formatln(F("WebSocket unsupported message type #%hhu (%lx): %u"),
        addr, ipAddressToNumber(wsServer.remoteIP(addr)), type);
}

void processCommand(const String& cmd) {
    if (cmd == "show-status") {
        Serial.println("MAC Address: " + WiFi.macAddress());
        if (WiFi.isConnected()) {
            annotateValue(F("Connected to"), WiFi.SSID());
            annotateValue(F("IP address"), WiFi.localIP());
            annotateValue(F("Hostname"), WiFi.hostname().isEmpty()
                ? F("NOT SET") : F("http://") + WiFi.hostname() + F(".local"));
            annotateValue(F("Time"), DateTime::now().toString());
            annotateValue(F("Uptime"), UPTIME.getUpTime());
            annotateValue(F("Started"), UPTIME.getOrigin());
        }
        else annotateValue(F("Disconnected, WiFi status"), WiFi.status());
    }
    else if (cmd == "list-networks") {
        const int8_t count = WiFi.scanNetworks();
        for (int8_t n = 0; n < count; n++) {
            printf_P("%-21s %i\n", WiFi.SSID(n).c_str(), WiFi.RSSI(n));
        }
    }
    else if (cmd == "restart") {
        Serial.println(F("Restarting..."));
        ESP.restart();
    }
    else Serial.println(F("Unknown command. Commands: show-status, list-networks, restart"));
    Serial.println();
}

void serialEvent() {
    if (scmd.update()) {
        processCommand(scmd.value());
        scmd.clear();
    }
}

void setup() {
    Serial.begin(SERIAL_SPEED);
    Serial.println(F("\n\n\n\n") + String(F(DEVICE_TITLE)));
    annotateValue(F("Firmware version"), F(FIRMWARE_VERSION));

    LED.init(PANEL_LED_PIN, PANEL_LED_BRIGHTNESS);

    annotateCriticalOperation(F("Initializing filesystem"),
        F("Unable to initialize filesystem, device HALTED"), LittleFS.begin());

    initNetwork();

    annotateCriticalOperation(F("Initializing time services"),
        F("Unable to initialize time services, device HALTED"), 
        // SNTPControl::setup(F("MSK-3"), F("192.168.0.20"), F(""), F("")));
        SNTPControl::setup(F("MSK-3"), F("192.168.0.20"), F("1.ru.pool.ntp.org"), F("time.nist.gov")));

    update.basicAuth(F(AUTH_USER), F(AUTH_PASS));
    update.begin();
    update2.init(F("/admin/update"), F("update.html"));

    webServer.on(F("/"), HTTP_GET, [&]() {
        WEBUI.sendTemplateBasedHTML(F("index.html"));
    });

    webServer.on(F("/stats"), HTTP_GET, [&]() {
        WEBUI.sendTemplateBasedHTML(F("stats.html"));
    });

    webServer.on(F("/data/history"), HTTP_GET, [&]() {
        WEBUI.sendTEXT(history.report());
    });

    webServer.on(UriRegex(F("/test/color/([a-fA-F0-9]+)")), HTTP_GET, [&]() {
        if (WEBUI.ensureAuthenticated()) {
            uint32_t color = strtoul(webServer.pathArg(0).c_str(), 0, 16);
            if (color) {
                LED.setColor(color);
                WEBUI.sendTEXT(F("LED color: #") + webServer.pathArg(0));
            }
            else {
                updateLedState();
                WEBUI.sendTEXT(F("LED state restored"));
            }
        }
    });

    // webServer.on(F("/test/msg"), HTTP_GET, [&]() {
    //     WEBUI.sendMesssagePageHTML(F("Message PAGE"), F("Message PAGE TEST"),
    //     true ? F("SUCCEEDED") : F("FAILED"),
    //     F("<hr><a href='/'>LANDING</a><a href='/admin'>ADMIN</a><a href='/admin/update'>UPDATE</a>"),
    //         F("This is error description"));
    // });

    // #include <uri/UriRegex.h>//////////////////////
    // webServer.on(UriRegex(F("/test/parg/([0-9]+)")), HTTP_GET, [&]() {
    //     WEBUI.sendTEXT(F("Path arg0 is: ") + webServer.pathArg(0));
    // });
    // webServer.on(F("/test/streamfile"), HTTP_GET, [&]() {
    //     File file = LittleFS.open(F("/update.html"), "r");        
    //     if (file.available())
    //         webServer.streamFile(file, F("text/html"));
    //     else WEBUI.sendTEXT(F("File not exists"));
    // });

    webServer.on(F("/test/sendfile"), HTTP_GET, [&]() {
        if (WEBUI.ensureAuthenticated())
            WEBUI.sendFILE(F("/update.html"));
    });

    webServer.on(F("/test/sendfilex"), HTTP_GET, [&]() {
        if (WEBUI.ensureAuthenticated())
            WEBUI.sendFILE2(F("/update.html"));
    });

    WEBUI.init();
    beginConnect();
    TOILET.init(CAT_TOILET_SENSOR_PIN);
    updateLedState();
}

void loop() {
    if (watchConnection()) {
        static bool update = true;
        if (update && UPTIME.tryUpdateOrigin()) {
            annotateValue(F("Time syncronized"), UPTIME.getOrigin().toString());
            update = false;
        }
        WEBUI.loop();
    }

    button.loop();
    TOILET.loop();
    LED.loop();
}
