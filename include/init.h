#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <SNTPControl.h>
#include <helpers/format.h>
#include <helpers/StringTokenizer.h>
#include <Log.h>
#include <system.h>
#include "annotate.h"

void initSerial() {
    Serial.begin(SERIAL_SPEED);
    Serial.println(F("\n\n\n\n") + String(F(DEVICE_TITLE)));
    Serial.println(F("========================\nFirmware version: ") + String(F(FIRMWARE_VERSION)));
    annotateValue(F("Firmware version"), F(FIRMWARE_VERSION));
}

void initFileSystem() {
    annotateCriticalOperation(F("Initializing filesystem"),
        F("Unable to initialize filesystem, device HALTED"), LittleFS.begin());
}

void initTimeSystem() {
    StringTokenizer st(F(SYNC_TIME));
    String tz = st.next(), s1 = st.next(), s2 = st.next(), s3 = st.next();
    if (tz.length() && s1.length()) {
        annotateCriticalOperation(F("Initializing time services"),
            F("Unable to initialize time services, device HALTED"), 
            SNTPControl::setup(std::move(tz), std::move(s1), std::move(s2), std::move(s3)));
    }
    else LOG.writeln(F("Time syncronization data not defined"));
}

void initNetwork() {
    String host(F(CONN_HOST));
    IPAddress addr, gate, mask, dns1, dns2;
    annotateCriticalOperation(F("Loading IP configuration"), F("Unable to load IP configuration, device HALTED"),
        addr.fromString(F(CONN_ADDR)) && gate.fromString(F(CONN_GATE)) && mask.fromString(F(CONN_MASK)));
    dns1.fromString(F(CONN_DNS1));
    dns2.fromString(F(CONN_DNS2));

    annotateCriticalOperation(F("Changing IP configuration"), F("Unable to configure IP, device HALTED"),
        WiFi.disconnect() && WiFi.mode(WIFI_STA) && WiFi.config(addr, gate, mask, dns1, dns2) && WiFi.hostname(host));
}

void beginConnect(const String& customSSID = "") {
    MDNS.end(); WiFi.persistent(false);
    systemLED(true);
    String ssid(F(CONN_SSID)), pass(F(CONN_PASS));
    ssid = customSSID.isEmpty() ? ssid : customSSID;
    annotateCriticalOperation(F("Starting connection"), F("Unable to start connection, device HALTED"),
        WiFi.disconnect() && (WiFi.begin(ssid, pass) == WL_DISCONNECTED || WiFi.status() == WL_CONNECTED), ssid.c_str());
}

void initNameServices() {
    String host(F(CONN_HOST));
    if (host.length())
        annotateOperation(F("Initializing mDNS"), MDNS.begin(host)
                && MDNS.addService(F("http"), F("tcp"), 80), host.c_str());
}

void onConnectionStatusChangedEvent();

bool watchConnection() {
    static wl_status_t statusp = WL_DISCONNECTED;
    const auto status = WiFi.status();
    if (status != statusp)  {
        if (status == WL_CONNECTED) {
            annotateValue(F("Connected SSID"), WiFi.SSID());
            annotateValue(F("Connection RSSI"), rssiToString(WiFi.RSSI()));
            annotateValue(F("IP address"), WiFi.localIP());
            systemLED(false);
            initNameServices();
        }
        else if (statusp == WL_CONNECTED) {
            LOG.writeln(F("Connection LOST"));
            systemLED(true);
        }
        else {
            annotateValue(F("Connection status changed"), status);
            systemLED(status != WL_CONNECTED);
        }
        onConnectionStatusChangedEvent();
    }
    if(status == WL_CONNECTED && MDNS.isRunning())
        MDNS.update();
    return (statusp = status) == WL_CONNECTED;
}
