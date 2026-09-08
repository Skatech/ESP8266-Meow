#pragma once

#include <Arduino.h>
#include <helpers/noncopyable.h>
#include <Log.h>
#include <vector.h>

#ifndef DEFAULT_TASK_SCHEDULER_CAPACITY
#define DEFAULT_TASK_SCHEDULER_CAPACITY 10
#endif

class Task {
protected:
    virtual void __task_proc() = 0;
    virtual uint16_t __task_trottle() { return 1; } // zero - task disabled
    virtual ~Task() {}
    friend class TaskScheduler;
};

class TaskScheduler {
    uint16_t _index, _round;
    vector<Task*> _tasks;

public:
    NONCOPYABLE(TaskScheduler)
    TaskScheduler(uint16_t capacity = DEFAULT_TASK_SCHEDULER_CAPACITY): _index(0), _round(0), _tasks(capacity) {}
    uint16_t count() { return _tasks.count(); }

    bool add(Task* task) {
        return _tasks.add(task);
    }

    bool remove(Task* task) {
        return _tasks.remove(task, true);
    }

    bool poll();
};

extern TaskScheduler SCHEDULER;
