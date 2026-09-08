#pragma once

#include <Arduino.h>
#include <WebSocketsServer.h>
#include <helpers/noncopyable.h>
#include <Log.h>
#include <TaskScheduler.h>

#define WEBSOCKETS_SERVER_PING_TIMEOUT 65000UL  // Client pings timeout in ms, disabled when zero

class WSService: public Task {
    WebSocketsServerCore::WebSocketServerEvent _handler;
    WebSocketsServer _server;
    bool _pinged[WEBSOCKETS_SERVER_CLIENT_MAX];    
    unsigned long _checked = 0;

protected:
    uint16_t __task_trottle() override { return WiFi.isConnected() ? 1U : 0U; }
    void __task_proc() {
        _server.loop();
        if (WEBSOCKETS_SERVER_PING_TIMEOUT && millis() - _checked >= WEBSOCKETS_SERVER_PING_TIMEOUT) {
            _checked = millis();
            for(uint8_t addr = 0; addr < WEBSOCKETS_SERVER_CLIENT_MAX; ++addr) {
                if (_pinged[addr]) {
                    _pinged[addr] = false;
                }
                else if (_server.clientIsConnected(addr)) {
                    // LOG.formatln(F("WebSocket client #%hhu (%lx) dropped (ping timeout)"),
                    //     addr, htonl(_server.remoteIP(addr)));
                    _server.disconnect(addr);
                }
            }
        }
    }

public:
    NONCOPYABLE(WSService)
    WSService(uint16_t port): _server(port) {}

    WebSocketsServer& server() {
        return _server;
    }

    inline bool send(const String& payload, uint8_t addr) {
        return _server.sendTXT(addr, const_cast<String&>(payload));
    }

    inline bool broadcast(const String& payload) {
        return _server.broadcastTXT(const_cast<String&>(payload));
    }

    // Bbroadcast payload when addr is 0xFF, send otherwise
    bool sendOrBroadcast(const String& payload, uint8_t addr = 0xff) {
        String& data = const_cast<String&>(payload);
        return (addr == 0xff) ? _server.broadcastTXT(data) : _server.sendTXT(addr, data);
    }

    void begin(WebSocketsServerCore::WebSocketServerEvent handler) {
        _handler = handler;
        _server.onEvent([this] (uint8_t addr, WStype_t type, uint8_t* payload, size_t length) {
            if (type == WStype_TEXT) {
                if (strncmp_P((const char*)payload, (PGM_P)F("PING"), 4U) == 0) {
                    _pinged[addr] = true;
                    _server.sendTXT(addr, (uint8_t*)"PONG", 4U);
                }
                else _handler(addr, type, payload, length);
            }
            else if (type == WStype_CONNECTED) {
                _pinged[addr] = true;
                _handler(addr, type, payload, length);
            }
            else if (type == WStype_DISCONNECTED) {
                _pinged[addr] = false;
                _handler(addr, type, payload, length);
            }
            else if (type == WStype_PING || type == WStype_PONG) {
            }
            else LOG.writeln(format(F("WebSocket unsupported message type #%hhu (%lx): %u"),
                addr, htonl(_server.remoteIP(addr)), type));
        });

        _server.begin();
        SCHEDULER.add(this);
    }
};
