#pragma once

#include <Log.h>
#include "WebService.h"
#include "WeightSensingService.h"

void onWeighsPagesRequestedEvent();
bool tryHandleWeightChangeWithLitter(float weight, float disperse);
extern WebService HTTP;
extern WeightSensingService HXSRV;

bool sendOrBroadcastWeight(uint8_t addr = 0xff) {
    String text = F("WEIGHT ") + String(HXSRV.weight(), 3);
    return addr == 0xFF ? SOCK.broadcast(text) : SOCK.send(text, addr);
}

void onWeightChangedEvent(float weight, float disperse) {
    if (!tryHandleWeightChangeWithLitter(weight, disperse)) {
        static float lastw = 0;
        static uint8_t skips = 0;
        if (disperse < 2.0f && (++skips >= 10 || std::abs(weight - lastw) >= 1.0f)) {
            skips = 0;
            lastw = weight;
            sendOrBroadcastWeight();
        }
    }
}

void webui_register_weighs_handlers() {
    HTTP.server().on(F("/weight"), HTTP_GET, [&]() {
        HTTP.sendTEXT(F("WEIGHT ") + String(HXSRV.weight(), 3));
    });

    HTTP.server().on(F("/weighs"), HTTP_GET, [&]() {
        HTTP.sendFILE(F("/webui/templates/weighs.html"));
        onWeighsPagesRequestedEvent();
    });

    HTTP.server().on(F("/admin/weighs"), HTTP_GET, [&]() {
        if (HTTP.ensureAuthenticated()) {
            HTTP.sendFILE(F("/webui/templates/weighs-setup.html"));
            onWeighsPagesRequestedEvent();
        }
    });

    HTTP.server().on(F("/admin/weighs"), HTTP_POST, [&]() {
        int status = 500;
        if (HTTP.isAuthenticated()) {
            String cmd = HTTP.server().arg(F("plain"));
            if (cmd == F("LOAD")) {
                if (annotateOperation(F("Loading weighs configuration"), HXSRV.load_config()))
                    status = 200;
            }
            else if (cmd == F("SAVE")) {
                if (annotateOperation(F("Saving weighs configuration"), HXSRV.save_config()))
                    status = 200;
            }
            else if (cmd == F("ZERO")) {
                HXSRV.set_zero();
                status = 200;
            }
            else if (cmd.startsWith(F("TRIM "))) {
                float expected = cmd.substring(5).toFloat();
                if (expected > 0) {
                    HXSRV.set_trim(expected);
                    status = 200;
                    LOG.writeln(format(F("Weigh scale updated: %f"), HXSRV.driver().get_scale()));
                }
                else status = 400;
            }
            else status = 400;
        }
        else status = 401;
        HTTP.sendTEXT(status == 200 ? F("OK") : F("FAILED"), status);
    });
}
