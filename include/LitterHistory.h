#pragma once

#include <Arduino.h>
#include <DateTime.h>
#include <helpers/noncopyable.h>

#define HISTORY_RECORDS_MAX 50


class LitterHistory {
    struct LitterHistoryRecord {
        uint32_t begin; // unix time of begin
        uint16_t waste; // waste time seconds since begin
        uint16_t clean; // clean time seconds since begin
        float landed;   // waste plus animal weight 
        float wasted;   // waste weight
    };

    LitterHistoryRecord _records[HISTORY_RECORDS_MAX];
    uint32_t _counter = 0;

public:
    NONCOPYABLE(LitterHistory)
    LitterHistory() {}

    void waste(uint32_t mswaste, float landed, float wasted) {
        auto& record = _records[_counter % HISTORY_RECORDS_MAX];
        record.waste = min((mswaste + 500) / 1000, (unsigned int)UINT16_MAX);
        record.begin = min(DateTime::now().toSecondsSinceEpoch() - record.waste - 3, (long long)UINT32_MAX);
        record.landed = landed;
        record.wasted = wasted;
        record.clean = 0;
        _counter ++;
    }

    void clean() {
        uint32_t i = (_counter == 0) ? 0 : (_counter - 1) % HISTORY_RECORDS_MAX;
        _records[i].clean = min(DateTime::now().toSecondsSinceEpoch() - _records[i].begin, (long long)UINT16_MAX);
    }

    String report() {
        char buffer[64];
        String result;
        for (uint32_t n = _counter > HISTORY_RECORDS_MAX ? _counter - HISTORY_RECORDS_MAX : 0; n < _counter; ++n) {
            auto rec = _records[n % HISTORY_RECORDS_MAX];
            sprintf_P(buffer, "%d %d %d %.1f %.1f\n", rec.begin, rec.waste, rec.clean, rec.landed, rec.wasted);
            result += buffer;
        }
        if (result.isEmpty()) {
            result += F("# No records found");
        }
        return result;
    }
};
