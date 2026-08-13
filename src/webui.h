#ifndef webui_h
#define webui_h

#include <Arduino.h>
#include <LittleFS.h>
#include <ESP8266WiFi.h>
#include <ESP8266NetBIOS.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>
#include <uri/UriRegex.h>


#include <libb64/cencode.h>
#include "WiFiServer.h"
#include "WiFiClient.h"
#include "ESP8266WebServer.h"
#include "FS.h"
#include "base64.h"
#include "detail/RequestHandlersImpl.h"
#include <StreamDev.h>
// #include <libb64/cencode.h>
// #include "WiFiServer.h"
// #include "WiFiClient.h"
// #include "detail/RequestHandlersImpl.h"
// #include <StreamDev.h>

#include "BasicAuth.h"
#include "Led.h"

ESP8266WebServer webServer(80);
WebSocketsServer wsServer(81);
bool wsClientsPings[WEBSOCKETS_SERVER_CLIENT_MAX];

void onWebSocketEvent(uint8_t addr, WStype_t type, uint8_t* payload, size_t length);

bool webSocketSendOrBroadcastText(const String& payload, uint8_t addr = 0xff) {
    String& data = const_cast<String&>(payload);
    return (addr == 0xff)
        ? wsServer.broadcastTXT(data)
        : wsServer.sendTXT(addr, data);
}

class WebUI {
public:
    WebUI(WebUI const&) = delete;
    WebUI(WebUI &&) = delete;
    WebUI& operator=(WebUI const&) = delete;
    WebUI& operator=(WebUI &&) = delete;
    WebUI() {}

    String loadTextFile(const String& filepath) {
        File file = LittleFS.open(filepath, "r");
        if (file.isFile()) {
            String data = file.readString();
            file.close();
            return data;
        }
        LOG.writeln(F("Text file not found: ") + filepath);
        return emptyString;
    }

    String loadTemplateHTML(const __FlashStringHelper* filename) {
        return loadTextFile(String(F("/webui/templates/")) + filename);
    }

    void sendHTML(const String& html, int code = 200) {
        webServer.send(code, F("text/html"), html);
    }

    // Sends: </webui/templates/FILE-ARG> + HTML-ARG
    void sendTemplatedHTML(const __FlashStringHelper* templateFileName, const String& html, int code = 200) {
        sendHTML(loadTemplateHTML(templateFileName) + html, code);
    }

    // Sends: </webui/templates/base.html> + </webui/templates/FILE-ARG> + HTML-ARG
    void sendTemplateBasedHTML(const __FlashStringHelper* templateFileName = nullptr,
                const String& html = emptyString, int code = 200) {
        sendHTML(loadTemplateHTML(F("base.html"))
            + (templateFileName ? loadTemplateHTML(templateFileName) : emptyString) + html, code);
    }

    void sendMesssagePageHTML(const __FlashStringHelper* title, const __FlashStringHelper* caption,
            const __FlashStringHelper* message, const __FlashStringHelper* footer = nullptr,
                const String& description = emptyString) {
        String html(F("<title>{TITLE}</title>"
            "<style>h2{margin-top: auto;} h4{margin-bottom: auto;}</style>"
            "<h1>{CAPTION}</h1><hr>"
            "<h2>{MESSAGE}</h2>"
            "<h4>{DESCR}</h4>"));
        html.replace(F("{TITLE}"), title);
        html.replace(F("{CAPTION}"), caption);
        html.replace(F("{MESSAGE}"), message);
        html.replace(F("{DESCR}"), description);
        if (footer)
            html.concat(footer);
        sendTemplateBasedHTML(nullptr, html);
    }

    void sendTEXT(const String& text, int code = 200) {
        webServer.send(code, F("text/plain"), text);
    }

    void sendFILE(const String& filepath, int code = 200) {
        File file = LittleFS.open(filepath, "r");
        if (file.isFile())
            webServer.streamFile(file, mime::getContentType(filepath));
        else sendNotFound(filepath);
        file.close();
    }

    void sendFILE2(const String& filepath, int code = 200) {
        File file = LittleFS.open(filepath, "r");
        if (file.isFile())
            webServer.stream(file, mime::getContentType(filepath));
        else sendNotFound(filepath);
        file.close();
    }

    void sendNotFound(const String& location) {
        sendHTML(F("Not found: ") + location, 404);
    }

    void sendREDIRECT(const String& location) {
        webServer.sendHeader(F("Location"), location, true);
        sendTEXT(emptyString, 303);
    }

    // Returns true when authenticated, otherwise requests authentication and return false
    bool ensureAuthenticated() {
        if (AUTH.isAuthenticated())
            return true;
        AUTH.tryAuthenticate();
        return false;
    }

    void loop() {
        webServer.handleClient();
        wsServer.loop();

        static auto lastcheck = 0;
        if (millis() - lastcheck >= 65000) {
            lastcheck = millis();
            for(uint8_t addr = 0; addr < WEBSOCKETS_SERVER_CLIENT_MAX; ++addr) {
                if (wsClientsPings[addr]) {
                    wsClientsPings[addr] = false;
                }
                else if (wsServer.clientIsConnected(addr)) {
                    LOG.formatln(F("WebSocket client #%hhu (%lx) dropped (ping timeout)"),
                        addr, ipAddressToNumber(wsServer.remoteIP(addr)));
                    wsServer.disconnect(addr);
                }
            }
        }
    }

    void init() {
        // webServer.on(F("/test/led"), HTTP_GET, [&]() {
        //     String arg = webServer.arg(F("color"));
        //     uint32_t rgb;
        //     if (sscanf(arg.c_str(), "%6x", &rgb) == 1) {
        //         LED.setColor(rgb);
        //         sendTEXT(F("Color set: #") + arg);
        //     }
        //     else sendTEXT(F("Color invalid: #") + arg);
        // });

        webServer.on(F("/admin"), HTTP_GET, [&]() {
            if (ensureAuthenticated())
                sendTemplateBasedHTML(F("admin.html"));
        });

        // webServer.on(F("/adminx"), HTTP_GET, [&]() {
        //     if (ensureAuthenticated()) {
        //         sendTemplateBasedHTML(nullptr, F(
        //             "<title>Device ADMIN</title><h1>Device ADMIN</h1><hr>"
        //             "<a href='/data/log'>LOGS</a><a href='/data/status'>STATUS</a>"
        //             "<a href='/admin/update'>UPDATE</a><a href='/admin/logout'>LOGOUT</a>"
        //             "<a href='/admin/restart'>RESTART</a><a href='/'>MAIN PAGE</a>"));
        //     }
        // });

        webServer.on(F("/admin/restart"), HTTP_GET, [&]() {
            if (ensureAuthenticated()) {
                sendHTML(loadTemplateHTML(F("base.html")) + F(
                    "<title>Device ADMIN</title><h1>Device restarting...</h1>"));
                webServer.close();
                ESP.restart();
            }
        });

        webServer.on(F("/admin/logout"), HTTP_GET, [&]() {
            if (AUTH.isAuthenticated())
                AUTH.tryAuthenticate();
            else sendREDIRECT(F("/"));
        });

        // webServer.on(F("/admin/ssid"), HTTP_GET, [&]() {
        //     String arg = webServer.arg(F("name"));
        //     if (arg.length() > 1) {
        //         sendTEXT(F("Connecting to: ") + arg);
        //         webServer.client().stopAll();
        //         beginConnect(arg);
        //     }
        //     else sendTEXT(F("Station name required"));
        // });

        // webServer.on(F("/admin/wsdico"), HTTP_GET, [&]() {
        //     String arg = webServer.arg(F("id"));
        //     if (arg.isEmpty()) {
        //         wsServer.disconnect();
        //         sendTEXT(F("WS client(s) disconnected: ALL"));
        //     }
        //     else {
        //         int id = arg.toInt();
        //         wsServer.disconnect(id);
        //         sendTEXT(String(F("WS client(s) disconnected: #")) + id);
        //     }
        // });

        webServer.on(F("/admin/disconnect"), HTTP_GET, [&]() {
            wsServer.disconnect();
            sendTEXT(F("WebSocket all clients disconnected"));
        });

        webServer.on(UriRegex(F("/admin/disconnect/([0-9]+)")), HTTP_GET, [&]() {
            auto addr = webServer.pathArg(0).toInt();
            if (addr >= 0 && addr < WEBSOCKETS_SERVER_CLIENT_MAX) {
                wsServer.disconnect(addr);
                sendTEXT(F("WebSocket client disconnected: ") + String(addr));
            }
            else sendTEXT(F("WebSocket invalid client address: ") + String(addr));
        });

        webServer.on(UriRegex(F("/admin/ssid/([a-zA-Z0-9]+)")), HTTP_GET, [&]() {
            String ssid = webServer.pathArg(0);
            sendTEXT(F("Connecting to SSID: ") + ssid);
            webServer.client().stopAll();
            beginConnect(ssid);
        });

        webServer.on(F("/data/log"), HTTP_GET, [&]() {
            if (ensureAuthenticated())
                sendTEXT(LOG.toString());
        });

        webServer.on(F("/data/status"), HTTP_GET, [&]() {
            if (ensureAuthenticated()) {
                String report(F(DEVICE_TITLE));
                report += F("\nFirmware version: ") + String(F(FIRMWARE_VERSION));
                report += F("\nConnected to: ") + WiFi.SSID();
                report += F("\nHostname: ") + WiFi.hostname();
                report += F("\nIP address: ") + WiFi.localIP().toString() + F(" / ") + ipAddressToLength(WiFi.subnetMask());
                report += F("\nGateway: ") + WiFi.gatewayIP().toString();
                report += F("\nDNS: ") + ipAddressToString(WiFi.dnsIP(0)) + F(", ") + ipAddressToString(WiFi.dnsIP(1));
                report += F("\nTime: ") + DateTime::now().toString();
                report += F("\nStarted: ") + String(UPTIME.getOrigin().toString());
                report += F("\nUptime: ") + timeSpanToString(UPTIME.getUpTime());

                uint32_t free, full; uint8_t frag;
                ESP.getHeapStats(&free, &full, &frag);
                report += format(F("\nMemory: %lu / %lu"), free, full);
                report += format(F("\nMemory fragmentation: %hhu%%"), frag);

                for(uint8_t i = 0; i < WEBSOCKETS_SERVER_CLIENT_MAX; ++i)
                    if (wsServer.clientIsConnected(i))
                        report += F("\nWS-connection ") + String(i) + F(": ") + ipAddressToString(wsServer.remoteIP(i));

                sendTEXT(report);
            }
        });

        // wsServer.enableHeartbeat(60000 * 5, 5000, 1);
        wsServer.onEvent(onWebSocketEvent);
        wsServer.begin();

        webServer.serveStatic("/", LittleFS, "/webui/static/", "max-age=3600"); //"max-age=3600" or "no-cache"
        webServer.begin();
    }    
};

WebUI WEBUI;

#endif