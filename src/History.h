#ifndef History_h
#define History_h

#include <Arduino.h>
#include <DateTime.h>

#define HISTORY_RECORDS_MAX 50

struct HistoryRecord {
    uint32_t begin;
    uint16_t waste;
    uint16_t clean;
};

class History {
public:
    History(History const&) = delete;
    History(History &&) = delete;
    History& operator=(History const&) = delete;
    History& operator=(History &&) = delete;
    History() {}

    void waste(uint32_t mswaste) {
        uint32_t i = _counter % HISTORY_RECORDS_MAX;
        _records[i].begin = min(DateTime::now().toSecondsSinceEpoch(), (long long)UINT32_MAX);
        _records[i].waste = min((mswaste + 500) / 1000, (unsigned int)UINT16_MAX);
        _records[i].clean = 0;
        _counter ++;
    }

    void clean() {
        uint32_t i = (_counter == 0) ? 0 : (_counter - 1) % HISTORY_RECORDS_MAX;
        _records[i].clean = min(DateTime::now().toSecondsSinceEpoch() - _records[i].begin, (long long)UINT16_MAX);
    }

    String report() {
        char buffer[32];
        String result;
        for (uint32_t n = _counter > HISTORY_RECORDS_MAX ? _counter - HISTORY_RECORDS_MAX : 0; n < _counter; ++n) {
            auto rec = _records[n % HISTORY_RECORDS_MAX];
            sprintf_P(buffer, "%d %d %d\n", rec.begin, rec.waste, rec.clean);
            result += buffer;
        }
        if (result.isEmpty()) {
            result += F("# No records found");
        }
        return result;
    }

private:
    HistoryRecord _records[HISTORY_RECORDS_MAX];
    uint32_t _counter = 0;
};

#endif