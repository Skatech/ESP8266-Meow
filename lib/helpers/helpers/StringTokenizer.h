#pragma once

#include <Arduino.h>

class StringTokenizer {
    String _str;
    const char *_sep;
    const char *_tok;

public:

    StringTokenizer(const String& str, const char* sep = nullptr): _str(str), _sep(sep ? sep : " ") {
        _tok = strtok(const_cast<char*>(_str.c_str()), (PGM_P)_sep);
    }

    StringTokenizer(String&& str, const char* sep = nullptr): _str(str), _sep(sep ? sep : " ") {
        _tok = strtok(const_cast<char*>(_str.c_str()), (PGM_P)_sep);
    }

    const char* next() {
        const char* res = _tok;
        _tok = strtok(nullptr, (PGM_P)_sep);
        return res;
    }
};