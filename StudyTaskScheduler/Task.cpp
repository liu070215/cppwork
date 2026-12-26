#include "Task.h"
#include "Encoding.h"
#include "DateUtil.h"
#include <sstream>

Task::Task()
    : id_(0), duration_(0), importance_(1), completed_(false) {}

Task::Task(int id, const std::string& course, const std::string& title,
           const std::string& deadline, int duration, int importance, bool completed)
    : id_(id), course_(course), title_(title), deadline_(deadline),
      duration_(duration), importance_(importance), completed_(completed) {}

int Task::id() const { return id_; }
const std::string& Task::course() const { return course_; }
const std::string& Task::title() const { return title_; }
const std::string& Task::deadline() const { return deadline_; }
int Task::duration() const { return duration_; }
int Task::importance() const { return importance_; }
bool Task::completed() const { return completed_; }

void Task::setCourse(const std::string& v) { course_ = v; }
void Task::setTitle(const std::string& v) { title_ = v; }
void Task::setDeadline(const std::string& v) { deadline_ = v; }
void Task::setDuration(int v) { duration_ = v; }
void Task::setImportance(int v) { importance_ = v; }
void Task::setCompleted(bool v) { completed_ = v; }

int Task::daysLeft(int todaySerial) const {
    return dateToSerial(deadline_) - todaySerial;
}

bool Task::isOverdue(int todaySerial) const {
    return !completed_ && daysLeft(todaySerial) < 0;
}

// Priority = urgency score + importance * 6.
// urgency: overdue 50 + min(overdueDays, 7), today 45, 1 day 40,
// 2 days 35, 3-5 days 25, 6-10 days 15, more than 10 days 5.
int Task::priority(int todaySerial) const {
    if (completed_) return 0;
    int d = daysLeft(todaySerial);
    int urgency = 0;
    if (d < 0) urgency = 50 + (-d > 7 ? 7 : -d);
    else if (d == 0) urgency = 45;
    else if (d == 1) urgency = 40;
    else if (d == 2) urgency = 35;
    else if (d <= 5) urgency = 25;
    else if (d <= 10) urgency = 15;
    else urgency = 5;
    return urgency + importance_ * 6;
}

std::string Task::statusText(int todaySerial) const {
    if (completed_) return "已完成";
    if (daysLeft(todaySerial) < 0) return "已逾期";
    return "未完成";
}

std::string Task::remainingText(int todaySerial) const {
    if (completed_) return "—";
    int d = daysLeft(todaySerial);
    if (d < 0) return "逾期" + std::to_string(-d) + "天";
    if (d == 0) return "今天截止";
    return std::to_string(d) + "天后";
}

std::string Task::toFileLine() const {
    std::ostringstream os;
    os << id_ << '|' << course_ << '|' << title_ << '|' << deadline_ << '|'
       << duration_ << '|' << importance_ << '|' << (completed_ ? 1 : 0);
    return os.str();
}
