#include "TaskManager.h"
#include "DateUtil.h"
#include "Utils.h"
#include <fstream>

TaskManager::TaskManager(const std::string& file) : file_(file), nextId_(1) {}

LoadResult TaskManager::load() {
    tasks_.clear();
    nextId_ = 1;
    LoadResult res;
    std::ifstream in(file_, std::ios::binary);
    if (!in) return res;
    res.fileFound = true;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (lineNo == 1 && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line = line.substr(3);
        }
        line = trim(line);
        if (line.empty()) continue;
        std::vector<std::string> p = split(line, '|');
        if (p.size() != 7) { ++res.skipped; continue; }
        int id = 0, duration = 0, importance = 0, done = 0;
        bool ok = parseInt(p[0], id) && parseInt(p[4], duration) &&
                  parseInt(p[5], importance) && parseInt(p[6], done);
        if (!ok || id <= 0 || p[1].empty() || p[2].empty() ||
            !isValidDateString(p[3]) || duration < 1 || duration > 600 ||
            importance < 1 || importance > 5 || (done != 0 && done != 1)) {
            ++res.skipped;
            continue;
        }
        bool dupId = false;
        for (size_t i = 0; i < tasks_.size(); ++i) {
            if (tasks_[i].id() == id) { dupId = true; break; }
        }
        if (dupId) { ++res.skipped; continue; }
        tasks_.push_back(Task(id, p[1], p[2], p[3], duration, importance, done == 1));
        ++res.loaded;
        if (id + 1 > nextId_) nextId_ = id + 1;
    }
    return res;
}

bool TaskManager::save() const {
    std::ofstream out(file_, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < tasks_.size(); ++i) {
        out << tasks_[i].toFileLine() << "\n";
    }
    out.flush();
    return out.good();
}

const std::string& TaskManager::file() const { return file_; }

const std::vector<Task>& TaskManager::tasks() const { return tasks_; }

Task* TaskManager::findById(int id) {
    for (size_t i = 0; i < tasks_.size(); ++i) {
        if (tasks_[i].id() == id) return &tasks_[i];
    }
    return nullptr;
}

const Task* TaskManager::findById(int id) const {
    for (size_t i = 0; i < tasks_.size(); ++i) {
        if (tasks_[i].id() == id) return &tasks_[i];
    }
    return nullptr;
}

int TaskManager::findDuplicateId(const std::string& course, const std::string& title,
                                 const std::string& deadline, int ignoreId) const {
    for (size_t i = 0; i < tasks_.size(); ++i) {
        const Task& t = tasks_[i];
        if (t.id() == ignoreId) continue;
        if (t.course() == course && t.title() == title && t.deadline() == deadline)
            return t.id();
    }
    return -1;
}

int TaskManager::addTask(const std::string& course, const std::string& title,
                         const std::string& deadline, int duration, int importance) {
    int id = nextId_++;
    tasks_.push_back(Task(id, course, title, deadline, duration, importance, false));
    return id;
}

bool TaskManager::modifyTask(int id, const std::string& course, const std::string& title,
                             const std::string& deadline, int duration, int importance) {
    Task* t = findById(id);
    if (!t) return false;
    t->setCourse(course);
    t->setTitle(title);
    t->setDeadline(deadline);
    t->setDuration(duration);
    t->setImportance(importance);
    return true;
}

bool TaskManager::removeTask(int id) {
    for (std::vector<Task>::iterator it = tasks_.begin(); it != tasks_.end(); ++it) {
        if (it->id() == id) {
            tasks_.erase(it);
            return true;
        }
    }
    return false;
}

bool TaskManager::toggleCompleted(int id, bool& newState) {
    Task* t = findById(id);
    if (!t) return false;
    t->setCompleted(!t->completed());
    newState = t->completed();
    return true;
}
