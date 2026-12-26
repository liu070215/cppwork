#ifndef SCHEDULER_H
#define SCHEDULER_H
#include "Task.h"
#include <string>
#include <utility>
#include <vector>

struct ScheduleResult {
    std::vector<Task> scheduled;
    std::vector<std::pair<Task, std::string> > skipped;
    int used = 0;
    int remaining = 0;
};

class Scheduler {
public:
    static std::vector<Task> sortedUnfinished(const std::vector<Task>& tasks, int todaySerial);
    static ScheduleResult greedyArrange(const std::vector<Task>& tasks, int todaySerial, int available);
    static std::vector<Task> knapsackSelect(const std::vector<Task>& tasks, int todaySerial,
                                            int available, int& totalDuration);
};

#endif
