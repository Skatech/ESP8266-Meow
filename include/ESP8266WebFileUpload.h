#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <Log.h>
#include "WebService.h"

extern WebService HTTP;

class ESP8266WebFileUpload {
    const __FlashStringHelper* _page;

    File _file;
    String _error;

public:
    NONCOPYABLE(ESP8266WebFileUpload)
    ESP8266WebFileUpload() {}

    // Arguments:
    //  uri - route for update GET and POST requests like "/admin/update-file"
    //  pageFilePath - name of GET request html file. like "/webui/templates/update-file.html",
    void init(const __FlashStringHelper* uri, const __FlashStringHelper* pageFilePath) {
        _page = pageFilePath;
        HTTP.server().on(uri, HTTP_GET, [&]() {
            if (HTTP.ensureAuthenticated())
                HTTP.sendFILE(_page);
        });

        HTTP.server().on(uri, HTTP_POST, [&]() {
            HTTP.sendMesssagePageHTML(F("File UPDATE"), F("File UPDATE"),
                F("<a href='/admin'>ADMIN</a>"), _error.isEmpty() ? F("SUCCEEDED") : F("FAILED"), _error);
        },
        [&]() {
            HTTPUpload& upload = HTTP.server().upload();
            if (upload.status == UPLOAD_FILE_START) {
                if (!HTTP.isAuthenticated()) {
                    setError(F("Not authenticated"));
                }
                else if (_file) {
                    setError(F("Already in progress"));
                }
                else if (upload.name != F("file")) {
                    setError(F("Invalid source"));
                }
                else {
                    String path = HTTP.server().arg(F("path"));
                    if (path.startsWith(F("/webui/"))) {
                        LOG.writeln(F("File upload starting: ") + path);
                        if(!(_file = LittleFS.open(path, "w")))
                            setError(F("Failed file opening"));
                    }
                    else setError(F("Invalid destination: '") + HTTP.server().arg(F("path")) + '\'');
                }
            }
            else if (_file && upload.status == UPLOAD_FILE_WRITE) {
                _file.write(upload.buf, upload.currentSize);
            }
            else if (_file && upload.status == UPLOAD_FILE_END) {
                LOG.writeln(F("File uploaded"));
                _file.close();
            }
            else if(upload.status == UPLOAD_FILE_ABORTED) {
                setError(F("Aborted"));
            }
            yield();
        });
    }

    void setError(String&& message) {
        LOG.writeln(F("File upload failed: ") + (_error = message));
        _file.close();
    }
};
