#pragma once

#include <system.h>

template <typename TElement> class vector {
public:
    typedef TElement item_t;
    typedef uint16_t size_t;

private:
    size_t _cap = 0, _cnt = 0;
    item_t* _buf = (item_t*)calloc(0, sizeof(item_t));

public:
    vector(const vector&) = delete;
    vector& operator=(const vector&) = delete;
    vector(vector&&) = delete;
    vector& operator=(vector&&) = delete;
    vector(size_t capacity = 0) {
        // Serial.print("calloc ");
        // Serial.println((unsigned long)_buf);
        if (capacity)
            reserve(capacity);
    }

    ~vector() {
        free(_buf);
        _cap = _cnt = 0;
        _buf = nullptr;
        // Serial.println(F("~destroyed"));
    }

    item_t& operator[](size_t index) {
        if (index < _cnt)
            return _buf[index];
        systemPANIC(F("FATAL: vector index out of range"));
    }

    bool add(const item_t& value) {
        if (_cnt < _cap || reserve(_cap + min((uint16_t)64U, max(_cap, (uint16_t)2U)))) {
            _buf[_cnt++] = value;
            return true;
        }
        return false;
    }

    size_t remove(const item_t& value, bool all = true) {
        size_t removed = 0;
        for (size_t i = 0U; i < _cnt; ++i) {
            if ((all || removed < 1U) && value == _buf[i])
                removed++;
            else if (removed)
                _buf[i - removed] = _buf[i];
        }
        _cnt -= removed;
        return removed;
    }

    inline size_t count() {
        return _cnt;
    }

    inline size_t capacity() {
        return _cap;
    }

    bool reserve(size_t capacity) {
        // Serial.print(F("reserve "));
        // Serial.print(capacity);
        if (capacity > _cap) {
            item_t* buf = (item_t*)realloc(_buf, capacity * sizeof(item_t));
            if (buf) {
                _cap = capacity;
                _buf = buf;
            }
            else {
                // Serial.println(F("FAIL"));
                return false;
            }
        }
        // Serial.print(" ");
        // Serial.print((unsigned long)_buf);
        // Serial.println(F(" SUCC"));
        return true;
    }
};
