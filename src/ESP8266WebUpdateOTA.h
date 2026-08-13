#ifndef DeviceUpdate_h
#define DeviceUpdate_h

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>

#include "Log.h"
#include "webui.h"

class ESP8266WebUpdateOTA {
public:
    ESP8266WebUpdateOTA(ESP8266WebServer& server) : _server(server) {}

    void basicAuth(String&& username, String&& password) {
        _username = std::move(username);
        _password = std::move(password);
    }

    void begin() {
        _server.on("/update", HTTP_POST, [&]() {
            _server.sendHeader(F("Connection"), F("close"));
            if (_error.isEmpty()) {
                _server.sendHeader(F("Location"), F("/"));
                _server.send(303, F("text/plain"), F("Update finished, restarting device..."));
                // _server.client().setNoDelay(true);
                // _server.client().stop();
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
                    // Serial.println(F("Update FAILED: ") + (_error = F("Invalid firmware file")));
                    // return;
                }

                if (upload.name == F("filesystem") && upload.filename.startsWith(F("littlefs"))) {
                    Serial.println(F("FILESYSTEM filename - OK"));
                }

                // if (upload.filename.startsWith(F("_"))) {
                //     Serial.println(F("Update FAILED: ") + (_error = F("Invalid firmware file")));
                //     return;
                // }

                // if (!((_username.isEmpty() && _password.isEmpty()) ||
                //         _server.authenticate(_username.c_str(), _password.c_str()))) {
                //     Serial.println(F("Update: Requesting anthentication..."));
                //     _server.requestAuthentication();
                //     return;
                // }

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

        _server.on("/isauth", HTTP_GET, [&]() {
            if (_username.isEmpty() && _password.isEmpty()) {
                _server.send(200, F("text/plain"), F("No credentials defined"));
            }
            else {
                _server.send(200, F("text/plain"),
                    _server.authenticate(_username.c_str(), _password.c_str()) ? F("Yep") : F("Nop"));
            }
        });

        _server.on("/authf", HTTP_GET, [&]() {
            if (_username.isEmpty() && _password.isEmpty()) {
                _server.send(303, F("text/plain"), F("Credentials not defined"));
            }
            else {
                Serial.println(F("Authentication requested"));
                _server.requestAuthentication();
            }
        });


        _server.on("/auth", HTTP_GET, [&]() {
            if (_username.isEmpty() && _password.isEmpty()) {
                _server.send(303, F("text/plain"), F("Credentials not defined"));
            }
            else if (_server.authenticate(_username.c_str(), _password.c_str())) {
                _server.send(200, F("text/plain"), F("Authentified already"));
            }
            else {
                Serial.println(F("Authentication requested"));
                _server.requestAuthentication();
            }
        });

        _server.on("/auth2", HTTP_GET, [&]() {
            if (_username.isEmpty() && _password.isEmpty()) {
                _server.send(303, F("text/plain"), F("Credentials not defined"));
            }
            else {
                if (_server.authenticate(_username.c_str(), _password.c_str())) {
                    _server.send(200, F("text/plain"), F("Authentication accepted")); //passed
                }
                else {
                    _server.send(200, F("text/html"), F("<h1>Authenticate!!!!</h1>"));
                    Serial.println(F("Authentication requested"));
                    _server.requestAuthentication();
                }
            }
        });

        _server.on("/auth3", HTTP_GET, [&]() {
            if (_username.isEmpty() && _password.isEmpty()) {
                _server.send(303, F("text/plain"), F("Auth ERROR: Credentials not defined"));
            }
            else {
                // _server.send(200, F("text/plain"), F("Auth: Enter credentials..."));
                Serial.println(F("PRE: requestAuthentication()"));
                _server.requestAuthentication();
                Serial.println(F("PRE: authenticate()"));
                _server.send(200, F("text/plain"),
                    _server.authenticate(_username.c_str(), _password.c_str())
                        ? F("Auth success!")
                        : F("Auth ERROR: Invalid credentials"));
                Serial.println(F("AFT: authenticate() and server.send()"));
            }
        });

        _server.serveStatic("/update", LittleFS, "/update.html", "no-cache"); //"max-age=3600" or "no-cache"
    }

private:
    String _error, _username, _password;
    ESP8266WebServer& _server;
};

class ESP8266WebUpdateOTA2 {
    const __FlashStringHelper* _htmlt;
    String _error;

public:
    ESP8266WebUpdateOTA2(ESP8266WebUpdateOTA2 const&) = delete;
    ESP8266WebUpdateOTA2(ESP8266WebUpdateOTA2 &&) = delete;
    ESP8266WebUpdateOTA2& operator=(ESP8266WebUpdateOTA2 const&) = delete;
    ESP8266WebUpdateOTA2& operator=(ESP8266WebUpdateOTA2 &&) = delete;
    ESP8266WebUpdateOTA2() {}

    void setError(String&& message) {
        LOG.writeln(F("Update FAILED: ") + (_error = message));
    }

    bool isLocalIP(const IPAddress& address) {
        return PP_HTONL(0xc0a80000UL) == (address.v4() & PP_HTONL(0xffff0000UL));
    }

    // Arguments:
    //  uri - route for OTA update GET and POST requests like "/admin/update"
    //  templateFileName - name of GET request template file. like "update.html" located in "/webui/templates/",
    //          "/webui/templates/base.html" also included
    void init(const __FlashStringHelper* uri, const __FlashStringHelper* templateFileName = nullptr) {
        webServer.on(uri, HTTP_POST, [&]() {
            webServer.sendHeader(F("Connection"), F("close"));
            WEBUI.sendMesssagePageHTML(F("Device UPDATE"), F("Device UPDATE"),
                _error.isEmpty() ? F("SUCCEEDED") : F("FAILED"),
                F("<hr><a href='/admin'>ADMIN</a><a href='/admin/update'>UPDATE</a>"),
                    _error.isEmpty() ? emptyString : Update.getErrorString());
            if (_error.isEmpty()) {
                // LOG.writeln(F("Update succeeded, restarting device..."));
                // WEBUI.sendREDIRECT(F("/"));
                webServer.client().stop();
                ESP.restart();
            }
            // else WEBUI.sendTEXT(F("Update FAILED: ") + _error);
        },
        [&]() {
            HTTPUpload& upload = webServer.upload();
            if (upload.status == UPLOAD_FILE_START) {
                _error = emptyString;
                LOG.writeln(F("Starting update OTA..."));
                if (!isLocalIP(webServer.client().remoteIP())) {
                    setError(F("Global connection"));
                }
                else if (!upload.filename.startsWith(upload.name)) {
                    setError(F("Invalid update image"));
                }
                else if (!AUTH.isAuthenticated()) {
                    setError(F("Not authentified"));
                }
                else if (upload.name == F("littlefs")) {
                    WiFiUDP::stopAll();
                    close_all_fs();
                    size_t size = ((size_t)FS_end - (size_t)FS_start);
                    if(!Update.begin(size, U_FS))
                        setError(F("Not enough space"));
                }
                else if (upload.name == F("firmware")) {
                    WiFiUDP::stopAll();
                    uint32_t size = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
                    if (!Update.begin(size, U_FLASH))
                        setError(F("Not enough space"));
                }
                else setError(F("Unexpected upload"));
            }
            else if (_error.isEmpty() && Update.isRunning() && upload.status == UPLOAD_FILE_WRITE) {
                if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
                    setError(F("Write data error - ") + Update.getErrorString());
            }
            else if (_error.isEmpty() && Update.isRunning() && upload.status == UPLOAD_FILE_END) {
                if (!Update.end(true))
                    setError(F("Finalize error - ") + Update.getErrorString());
            }
            else if(upload.status == UPLOAD_FILE_ABORTED) {
                setError(F("Upload aborted"));
                Update.end();
            } 
            yield();
        });

        if (templateFileName) {
            _htmlt = templateFileName;
            webServer.on(uri, HTTP_GET, [&]() {
                if (WEBUI.ensureAuthenticated())
                    WEBUI.sendTemplateBasedHTML(_htmlt);
            });
        }
    }
};

#endif
