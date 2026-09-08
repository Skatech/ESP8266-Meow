#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <Log.h>
#include "WebService.h"

extern WebService HTTP;

class ESP8266WebUpdateOTA {
    const __FlashStringHelper* _page;
    String _error;

public:
    NONCOPYABLE(ESP8266WebUpdateOTA)
    ESP8266WebUpdateOTA() {}

    void setError(String&& message) {
        LOG.writeln(F("Update FAILED: ") + (_error = message));
    }

    // Arguments:
    //  uri - route for OTA update GET and POST requests like "/admin/update"
    //  pageFilePath - name of GET request html file. like "/webui/templates/update-device.html",
    void init(const __FlashStringHelper* uri, const __FlashStringHelper* pageFilePath) {
        _page = pageFilePath;
        HTTP.server().on(uri, HTTP_GET, [&]() {
            if (HTTP.ensureAuthenticated())
                HTTP.sendFILE(_page);
        });

        HTTP.server().on(uri, HTTP_POST, [&]() {
            HTTP.server().sendHeader(F("Connection"), F("close"));
            HTTP.sendMesssagePageHTML(F("Device UPDATE"), F("Device UPDATE"),
                F("<a href='/admin'>ADMIN</a>"), _error.isEmpty() ? F("SUCCEEDED") : F("FAILED"),
                    _error.isEmpty() ? F("Wait until device restarted and initialized") : _error);
            if (_error.isEmpty()) {
                HTTP.server().client().stop();
                LOG.writeln(F("Update succeeded, restarting device..."));
                ESP.restart();
            }
        },
        [&]() {
            HTTPUpload& upload = HTTP.server().upload();
            if (upload.status == UPLOAD_FILE_START) {
                _error = emptyString;
                LOG.writeln(F("Starting update OTA..."));
                if (!HTTP.isAuthenticated()) {
                    setError(F("Not authentified"));
                }
                else if (!upload.filename.startsWith(upload.name)) {
                    setError(F("Invalid update image"));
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
    }
};
