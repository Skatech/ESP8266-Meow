#include "TaskScheduler.h"

bool TaskScheduler::poll() {
    for(uint8_t n = 0; n < _tasks.count(); ++n) {
        if (_index >= _tasks.count()) {
            _index = 0;
            _round++;
        }
        Task& task = *_tasks[_index++];
        auto trottle = task.__task_trottle();
        if (trottle == 1U || (trottle && ((_round + _index) % trottle < 1U))) {
            task.__task_proc();
            return true;
        }
    }
    return false;
}

TaskScheduler SCHEDULER;
