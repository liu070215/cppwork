#include "Scheduler.h"
#include "Encoding.h"
#include "Utils.h"
#include <algorithm>

static bool hasHigherPriority(const Task& a, const Task& b, int todaySerial) {
    int pa = a.priority(todaySerial);
    int pb = b.priority(todaySerial);
    if (pa != pb) return pa > pb;
    if (a.deadline() != b.deadline()) return a.deadline() < b.deadline();
    if (a.duration() != b.duration()) return a.duration() < b.duration();
    return a.id() < b.id();
}

std::vector<Task> Scheduler::sortedUnfinished(const std::vector<Task>& tasks, int todaySerial) {
    std::vector<Task> list;
    for (size_t i = 0; i < tasks.size(); ++i) {
        if (!tasks[i].completed()) list.push_back(tasks[i]);
    }
    std::sort(list.begin(), list.end(), [todaySerial](const Task& a, const Task& b) {
        return hasHigherPriority(a, b, todaySerial);
    });
    return list;
}

ScheduleResult Scheduler::greedyArrange(const std::vector<Task>& tasks, int todaySerial, int available) {
    ScheduleResult res;
    res.remaining = available;
    std::vector<Task> list = sortedUnfinished(tasks, todaySerial);
    for (size_t i = 0; i < list.size(); ++i) {
        const Task& t = list[i];
        if (t.duration() > available) {
            res.skipped.push_back(std::make_pair(
                t, "单项用时超过总可用时间（需 " + std::to_string(t.duration()) +
                   " 分钟，可用 " + std::to_string(available) + " 分钟）"));
        } else if (t.duration() <= res.remaining) {
            res.scheduled.push_back(t);
            res.used += t.duration();
            res.remaining -= t.duration();
        } else {
            res.skipped.push_back(std::make_pair(
                t, "剩余时间不足（需 " + std::to_string(t.duration()) +
                   " 分钟，仅剩 " + std::to_string(res.remaining) + " 分钟）"));
        }
    }
    return res;
}

// 0/1 knapsack: weight = duration, value = duration, capacity = available.
// Maximises the total scheduled time inside the available time.
std::vector<Task> Scheduler::knapsackSelect(const std::vector<Task>& tasks, int todaySerial,
                                            int available, int& totalDuration) {
    std::vector<Task> items = sortedUnfinished(tasks, todaySerial);
    int n = static_cast<int>(items.size());
    std::vector<std::vector<int> > dp(n + 1, std::vector<int>(available + 1, 0));
    for (int i = 1; i <= n; ++i) {
        int w = items[i - 1].duration();
        for (int c = 0; c <= available; ++c) {
            dp[i][c] = dp[i - 1][c];
            if (w <= c) {
                int candidate = dp[i - 1][c - w] + w;
                if (candidate > dp[i][c]) dp[i][c] = candidate;
            }
        }
    }
    totalDuration = dp[n][available];
    std::vector<Task> chosen;
    int c = available;
    for (int i = n; i >= 1; --i) {
        if (dp[i][c] != dp[i - 1][c]) {
            chosen.push_back(items[i - 1]);
            c -= items[i - 1].duration();
        }
    }
    std::reverse(chosen.begin(), chosen.end());
    return chosen;
}
