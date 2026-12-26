#ifndef TASKMANAGER_H
#define TASKMANAGER_H
#include "Task.h"
#include <string>
#include <vector>

struct LoadResult {
    bool fileFound = false;
    int loaded = 0;
    int skipped = 0;
};

class TaskManager {
public:
    explicit TaskManager(const std::string& file);

    LoadResult load();
    bool save() const;
    const std::string& file() const;

    const std::vector<Task>& tasks() const;
    Task* findById(int id);
    const Task* findById(int id) const;
    int findDuplicateId(const std::string& course, const std::string& title,
                        const std::string& deadline, int ignoreId = -1) const;

    int addTask(const std::string& course, const std::string& title,
                const std::string& deadline, int duration, int importance);
    bool modifyTask(int id, const std::string& course, const std::string& title,
                    const std::string& deadline, int duration, int importance);
    bool removeTask(int id);
    bool toggleCompleted(int id, bool& newState);

private:
    std::string file_;
    std::vector<Task> tasks_;
    int nextId_;
};

#endif
