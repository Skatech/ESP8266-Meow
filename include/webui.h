#pragma once

#include <uri/UriRegex.h>
#include <helpers/ip.h>
#include <helpers/format.h>
#include <Log.h>
#include <annotate.h>
#include <DateTime.h>
#include <UptimeWatcher.h>
#include <SNTPControl.h>
#include <PerformanceCounter.h>
#include "WebService.h"
#include "WSService.h"
#include "init.h"

extern WSService SOCK;
extern WebService HTTP;
extern PerformanceCounter PERF;

void webui_register_handlers() {
    HTTP.server().on(F("/admin"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated())
            HTTP.sendFILE(F("/webui/templates/admin.html"));
    });

    HTTP.server().on(F("/admin/logs"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated())
            HTTP.sendFILE(F("/webui/templates/admin-logs.html"));
    });

    HTTP.server().on(F("/admin/restart"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            HTTP.sendMesssagePageHTML(F("Device ADMIN"), F("Device ADMIN"),
                F("<a href='/admin'>ADMIN</a>"), F("Restarting..."), F("Wait until device restarted and initialized"));
            HTTP.server().client().stop();
            delay(100);
            ESP.restart();
        }
    });

    HTTP.server().on(F("/admin/logout"), HTTP_GET, [&]() {
        if (HTTP.isAuthenticated())
            HTTP.server().requestAuthentication();
        else HTTP.sendREDIRECT(F("/"));
    });

    HTTP.server().on(F("/admin/disconnect"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            SOCK.server().disconnect();
            HTTP.sendTEXT(F("WebSocket all clients disconnected"));
        }
    });

    HTTP.server().on(UriRegex(F("/admin/txpwr/(([0-9]*[.])?[0-9]+)")), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            auto txpwr = HTTP.server().pathArg(0).toFloat();
            if (txpwr >= 0 && 20.5f >= txpwr) {
                WiFi.setOutputPower(txpwr);
                HTTP.sendTEXT(F("WiFi output power set: ") + String(txpwr));
            }
            else HTTP.sendTEXT(F("WiFi output power value out of range: ") + String(txpwr));
        }
    });


    HTTP.server().on(UriRegex(F("/admin/disconnect/([0-9]+)")), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            auto addr = HTTP.server().pathArg(0).toInt();
            if (addr >= 0 && addr < WEBSOCKETS_SERVER_CLIENT_MAX) {
                SOCK.server().disconnect(addr);
                HTTP.sendTEXT(F("WebSocket client disconnected: ") + String(addr));
            }
            else HTTP.sendTEXT(F("WebSocket invalid client address: ") + String(addr));
        }
    });

    HTTP.server().on(UriRegex(F("/admin/ssid/([a-zA-Z0-9]+)")), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            String ssid = HTTP.server().pathArg(0);
            HTTP.sendTEXT(F("Connecting to SSID: ") + ssid);
            HTTP.server().client().stopAll();
            beginConnect(ssid);
        }
    });

    HTTP.server().on(F("/data/log"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated())
            HTTP.sendTEXT(LOG.toString());
    });

    HTTP.server().on(F("/data/status"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            String report(F(DEVICE_TITLE));
            report += F("\nFirmware version: ") + String(F(FIRMWARE_VERSION));
            report += F("\nConnected to: ") + WiFi.SSID();
            report += F("\nSignal Strength (RSSI): ") + rssiToString(WiFi.RSSI());
            report += F("\nHostname: ") + WiFi.hostname();

            report += F("\nMAC address: ") + WiFi.macAddress();
            report += F("\nIP address: ") + WiFi.localIP().toString() + F(" / ") + IP::toLength(WiFi.subnetMask());
            report += F("\nGateway: ") + WiFi.gatewayIP().toString();
            report += F("\nDNS: ") + WiFi.dnsIP(0).toString() + F(", ") + IP::toString(WiFi.dnsIP(1));
            
            report += F("\n") + SNTPControl::toString();
            report += F("\nTime: ") + DateTime::now().toString();
            report += F("\nStarted: ") + UPTIME.getOrigin().toString();
            report += F("\nUptime: ") + secondsToString(UPTIME.getUpTime());
            report += format(F("\nHeap free / fragmented: %lu / %hhu%%"), ESP.getFreeHeap(), ESP.getHeapFragmentation());

            for(uint8_t i = 0; i < WEBSOCKETS_SERVER_CLIENT_MAX; ++i)
                if (SOCK.server().clientIsConnected(i))
                    report += format(F("\nWS-connection #%hhu: %s"),
                        i, SOCK.server().remoteIP(i).toString().c_str());
            
            report += F("\nScheduler tasks: ") + String(SCHEDULER.count());
            report += F("\n") + PERF.report(F("Scheduler"));
            HTTP.sendTEXT(report);
        }
    });

    HTTP.server().on(F("/admin/perfrst"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated())
            PERF.reset();
        HTTP.sendREDIRECT(F("/admin"));
    });

    HTTP.server().onNotFound([&]() {
        HTTP.sendMesssagePageHTML(F(DEVICE_TITLE), F(DEVICE_TITLE),
            F("<a href='/admin'>ADMIN</a>"), F("404 - Not found:"), HTTP.server().uri(), 404);
    });
}
