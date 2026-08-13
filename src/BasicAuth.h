#ifndef BasicAuth_h
#define BasicAuth_h

#include <Arduino.h>
#include <ESP8266WebServer.h>

extern ESP8266WebServer webServer;

class BasicAuth {
    String _username, _password;

public:
    BasicAuth() {
        _username = F(AUTH_USER);
        _password = F(AUTH_PASS);
    }

    BasicAuth(String&& username, String&& password) {
        _username = std::move(username);
        _password = std::move(password);
    }

    bool isAuthenticated() {
        return (_username.isEmpty() && _password.isEmpty()) || 
            webServer.authenticate(_username.c_str(), _password.c_str());
    }

    void tryAuthenticate() {
        webServer.requestAuthentication();
    }
};

BasicAuth AUTH;

#endif