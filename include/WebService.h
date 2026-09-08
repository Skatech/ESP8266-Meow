#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <ESP8266WebServer.h>
#include <helpers/noncopyable.h>
#include <helpers/ip.h>
#include <helpers/fs.h>
#include <TaskScheduler.h>
#include "HTMLTemplates.h"

class WebService: public Task {
    ESP8266WebServer _server;
    String _username, _password;
    IPAddress _addrfrom, _addrlast;

protected:
    uint16_t __task_trottle() override { return WiFi.isConnected() ? 1U : 0U; }
    void __task_proc() { _server.handleClient(); }

public:
    NONCOPYABLE(WebService)
    WebService(uint16_t port): _server(port) {}

    ESP8266WebServer& server() {
        return _server;
    }

    String loadTemplateHTML(const __FlashStringHelper* filename) {
        String data;
        readTextFile(String(F("/webui/templates/")) + filename, data);
        return data;
    }

    void sendHTML(const String& html, int code = 200) {
        _server.send(code, F("text/html"), html);
    }

    void sendMesssagePageHTML(const __FlashStringHelper* title, const __FlashStringHelper* caption,
            const __FlashStringHelper* links, const __FlashStringHelper* message, const String& description = emptyString, int code = 200) {
        String html(HTMLTemplates::MessagePage());
        html.replace(F("{TITLE}"), title);
        html.replace(F("{CAPTION}"), caption);
        html.replace(F("{LINKS}"), links);
        html.replace(F("{MESSAGE}"), message);
        html.replace(F("{DESCRIPTION}"), description);
        sendHTML(html, code);
    }

    void sendTEXT(const String& text, int code = 200) {
        _server.send(code, F("text/plain"), text);
    }

    void sendFILE(const String& filepath, int code = 200) {
        File file = LittleFS.open(filepath, "r");
        if (file.isFile())
            _server.streamFile(file, mime::getContentType(filepath));
            // _server.stream(file, mime::getContentType(filepath));
        else sendNotFound(filepath);
        file.close();
    }

    void sendNotFound(const String& location) {
        sendHTML(F("Not found: ") + location, 404);
    }

    void sendREDIRECT(const String& location) {
        _server.sendHeader(F("Location"), location, true);
        sendTEXT(emptyString, 303);
    }

    void setAuthData(String&& data) {
        StringTokenizer st(data);
        _username = st.next();
        _password = st.next();
        _addrfrom = IP::fromString(st.next());
        _addrlast = IP::fromString(st.next());
    }

    bool isAuthenticated() {
        return IP::isInRange(_server.client().remoteIP(), _addrfrom, _addrlast)
            && ((_username.isEmpty() && _password.isEmpty()) || 
                _server.authenticate(_username.c_str(), _password.c_str()));
    }

    // Returns true when authenticated, otherwise requests authentication and return false
    bool ensureAuthenticated() {
        if (isAuthenticated())
            return true;
        _server.requestAuthentication();
        return false;
    }

    void begin() {
        _server.serveStatic("/", LittleFS, "/webui/static/", "max-age=3600"); //"max-age=3600" or "no-cache"
        _server.begin();
        SCHEDULER.add(this);
    }    
};
