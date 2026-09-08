
#include <Log.h>
#include <system.h>
#include "annotate.h"

bool annotateOperation(const __FlashStringHelper* title, bool result, const char* param) {
    LOG.write(title);
    if (param) {
        LOG.write(F(" ("));
        LOG.write(param);
        LOG.write(F(")... "));
    }
    else LOG.write(F("... "));
    LOG.writeln(result ? F("OK") : F("FAILED"));
    return result;
}

void annotateCriticalOperation(const __FlashStringHelper* title,
        const __FlashStringHelper* error, bool result, const char* param) {
    if (!annotateOperation(title, result, param))
        systemPANIC(error);
}