#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
#include <helpers/noncopyable.h>
// #include "Log.h"
// #include "webui.h"

class ESP8266LegacyWebOTA {
    const __FlashStringHelper* _page;
    String _error, _username, _password;
    ESP8266WebServer& _server;


public:
    NONCOPYABLE(ESP8266LegacyWebOTA)
    ESP8266LegacyWebOTA(ESP8266WebServer& server) : _server(server) {}

    void basicAuth(String&& username, String&& password) {
        _username = std::move(username);
        _password = std::move(password);
    }

    // Arguments:
    //  uri - route for OTA update GET and POST requests like "/admin/update"
    //  pageFilePath - name of GET request html file. like "/webui/templates/update-device.html",
    void init(const __FlashStringHelper* uri, const __FlashStringHelper* pageFilePath) {
        _page = pageFilePath;
        _server.on(uri, HTTP_GET, [&]() {
            File file = LittleFS.open(_page, "r");
            if (file.isFile())
                _server.streamFile(file, mime::getContentType(_page));
            else _server.send(200, F("text/plain"), F("Can not send OTA web page"));
            file.close();
        });

        _server.on(uri, HTTP_POST, [&]() {
            _server.sendHeader(F("Connection"), F("close"));
            if (_error.isEmpty()) {
                _server.send(200, F("text/plain"), F("Update finished, restarting device..."));
                _server.client().stop();
                Serial.println(F("Restarting device..."));
                delay(100);
                ESP.restart();
            }
            else _server.send(303, F("text/plain"), F("Update FAILED: ") + _error);
        },
        [&]() {
            HTTPUpload& upload = _server.upload();
            if (upload.status == UPLOAD_FILE_START) {
                _error = emptyString;
                if ((_server.client().remoteIP().v4() & PP_HTONL(0xffff0000UL)) != PP_HTONL(0xc0a80000UL)) { // not 192.168.X.X
                    Serial.println(F("Update FAILED: ") + (_error = F("Suspicious connection")));
                    return;
                }

                if (upload.name == F("firmware") && upload.filename.startsWith(F("firmware"))) {
                    Serial.println(F("FIRMAWRE filename - OK"));
                }

                if (upload.name == F("filesystem") && upload.filename.startsWith(F("littlefs"))) {
                    Serial.println(F("FILESYSTEM filename - OK"));
                }

                if (!((_username.isEmpty() && _password.isEmpty()) ||
                        _server.authenticate(_username.c_str(), _password.c_str()))) {
                    Serial.println(F("Update FAILED: ") + (_error = F("Authentication required")));
                    return;
                }
                
                WiFiUDP::stopAll();
                if (upload.name == F("filesystem")) {
                    size_t size = ((size_t)FS_end - (size_t)FS_start);
                    close_all_fs();
                    Serial.print(F("Initializing filesystem update... "));
                    Serial.println(Update.begin(size, U_FS) ? F("OK") : F("FAILED: ") + (_error = Update.getErrorString()));
                }
                else if (upload.name == F("firmware")) {
                    Serial.print(F("Initializing firmware update... "));
                    uint32_t size = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
                    Serial.println(Update.begin(size, U_FLASH) ? F("OK") : F("FAILED: ") + (_error = Update.getErrorString()));
                }
                else Serial.println(F("Update FAILED: ") + (_error = Update.getErrorString()));

            } else if (_error.isEmpty() && Update.isRunning() && upload.status == UPLOAD_FILE_WRITE) {
                if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
                    Serial.println(F("Update FAILED: ") + (_error = Update.getErrorString()));
            } else if (_error.isEmpty() && Update.isRunning() && upload.status == UPLOAD_FILE_END) {
                Serial.print(F("Update writing finalize... "));
                Serial.println(Update.end(true) ? F("OK") : F("FAILED: ") + (_error = Update.getErrorString()));
            }
            else if(upload.status == UPLOAD_FILE_ABORTED) {
                Serial.println(F("Update FAILED: ") + (_error =  F("Upload ABORTED")));
                Update.end();
            } 
            yield();
        });

        // _server.serveStatic("/update", LittleFS, "/update.html", "no-cache"); //"max-age=3600" or "no-cache"
    }
};
