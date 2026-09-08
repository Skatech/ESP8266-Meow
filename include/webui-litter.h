#pragma once

#include <Log.h>
#include "WebService.h"
#include "WeightSensingService.h"
#include "WeightDetector.h"
#include "Litter.h"

extern WebService HTTP;
extern WeightSensingService HXSRV;

WeightDetector WEIGHTDT;
Litter LITTER;

void onWeighsPagesRequestedEvent() {
    LITTER.changeState(WEIGHS);
}

void onWeightDetectorEvent(bool activated, uint32_t mspassed, float wlanded, float wwasted) {
    LITTER.changeState(activated ? LANDED : WASTED, mspassed, wlanded, wwasted);
}

bool tryHandleWeightChangeWithLitter(float weight, float disperse) {
    auto state = LITTER.state();
    if (state == CLEAN || state == LANDED) {
        // if (disperse < 2.0f)
        WEIGHTDT.update(weight, disperse);
        // else WEIGHTDT.fails += 1;
        return true;
    }
    return state == WASTED;
}

void webui_register_litter_handlers() {
    HTTP.server().on(F("/"), HTTP_GET, [&]() {
        HTTP.sendFILE(F("/webui/templates/litter.html"));
    });

    HTTP.server().on(F("/litter/history"), HTTP_GET, [&]() {
        HTTP.sendFILE(F("/webui/templates/litter-history.html"));
    });

    HTTP.server().on(F("/data/litter-history"), HTTP_GET, [&]() {
        HTTP.sendTEXT(LITTER.historyReport());
    });
}