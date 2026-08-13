#ifndef network_h
#define network_h

#include <Arduino.h>
#include <ESP8266WiFi.h>
// #include <ESP8266NetBIOS.h>
#include <ESP8266mDNS.h>
#include "Log.h"

void initNetwork() {
    String host(F(CONN_HOST));
    IPAddress addr, gate, mask, dns1, dns2;
    annotateCriticalOperation(F("Loading IP configuration"), F("Unable to load IP configuration, device HALTED"),
        addr.fromString(F(CONN_ADDR)) && gate.fromString(F(CONN_GATE)) && mask.fromString(F(CONN_MASK)));
    dns1.fromString(F(CONN_DNS1));
    dns2.fromString(F(CONN_DNS2));

    // annotateValue(F("Host"), host);
    // annotateValue(F("Addr"), addr);
    // annotateValue(F("Gate"), gate);
    // annotateValue(F("Mask"), mask);
    // annotateValue(F("DNS1"), dns1);
    // annotateValue(F("DNS2"), dns2);

    annotateCriticalOperation(F("Changing IP configuration"), F("Unable to configure IP, device HALTED"),
        WiFi.disconnect() && WiFi.mode(WIFI_STA) && WiFi.config(addr, gate, mask, dns1, dns2) && WiFi.hostname(host));
}

void initNameServices() {
    String host(F(CONN_HOST));
    if (host.length()) {
        // annotateOperation(F("Initializing NetBIOS"), NBNS.begin(host.c_str()), host.c_str());
        annotateOperation(F("Initializing mDNS"), MDNS.begin(host)
                && MDNS.addService(F("http"), F("tcp"), 80), host.c_str());
        // annotateValue(F("Hostname"), F("http://") + host + F(".local"));
    }
}

void beginConnect(const String& customSSID = "") {
    // NBNS.end();
    MDNS.end();
    turnLED(true);
    String ssid(F(CONN_SSID)), pass(F(CONN_PASS));
    ssid = customSSID.isEmpty() ? ssid : customSSID;
    annotateCriticalOperation(F("Connecting"), F("Unable to start connection, device HALTED"),
        WiFi.disconnect() && (WiFi.begin(ssid, pass) == WL_DISCONNECTED || WiFi.status() == WL_CONNECTED), ssid.c_str());
}

void onConnectionStatusChangedEvent();

bool watchConnection() {
    static wl_status_t statusp = WL_DISCONNECTED;
    const auto status = WiFi.status();
    if (status != statusp)  {
        if (status == WL_CONNECTED) {
            annotateValue(F("Connected, IP address"), WiFi.localIP());
            turnLED(false);
            initNameServices();
            // Serial.println("Device READY!\n");
            LOG.writeln("Device READY!\n");
        }
        else if (statusp == WL_CONNECTED) {
            // Serial.println("Connection LOST");
            LOG.writeln("Connection LOST");
            turnLED(true);
        }
        else {
            annotateValue(F("Connection status changed"), status);
            turnLED(status != WL_CONNECTED);
        }
        onConnectionStatusChangedEvent();
    }
    if(status == WL_CONNECTED && MDNS.isRunning())
        MDNS.update();
    return (statusp = status) == WL_CONNECTED;
}

#endif