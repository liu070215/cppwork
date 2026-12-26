#ifndef TASK_H
#define TASK_H
#include <string>

class Task {
public:
    Task();
    Task(int id, const std::string& course, const std::string& title,
         const std::string& deadline, int duration, int importance, bool completed);

    int id() const;
    const std::string& course() const;
    const std::string& title() const;
    const std::string& deadline() const;
    int duration() const;
    int importance() const;
    bool completed() const;

    void setCourse(const std::string& v);
    void setTitle(const std::string& v);
    void setDeadline(const std::string& v);
    void setDuration(int v);
    void setImportance(int v);
    void setCompleted(bool v);

    int daysLeft(int todaySerial) const;
    bool isOverdue(int todaySerial) const;
    int priority(int todaySerial) const;
    std::string statusText(int todaySerial) const;
    std::string remainingText(int todaySerial) const;
    std::string toFileLine() const;

private:
    int id_;
    std::string course_;
    std::string title_;
    std::string deadline_;
    int duration_;
    int importance_;
    bool completed_;
};

#endif
