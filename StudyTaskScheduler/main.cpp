#include "Encoding.h"
#include "Utils.h"
#include "DateUtil.h"
#include "Task.h"
#include "TaskManager.h"
#include "Scheduler.h"
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

static const int W_ID = 4;
static const int W_COURSE = 12;
static const int W_TITLE = 22;
static const int W_DATE = 10;
static const int W_DUR = 8;
static const int W_IMP = 4;
static const int W_STATUS = 6;
static const int W_REMAIN = 10;
static const int W_PRI = 6;

static string readLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return trim(s);
}

static int promptId(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        int v = 0;
        if (parseInt(s, v) && v >= 0) return v;
        cout << "请输入有效的任务编号（0 取消）。\n";
    }
}

static int promptIntRange(const string& prompt, int lo, int hi, const string& errMsg) {
    while (true) {
        string s = readLine(prompt);
        int v = 0;
        if (parseInt(s, v) && v >= lo && v <= hi) return v;
        cout << errMsg << "\n";
    }
}

static int promptIntKeep(const string& prompt, int current, int lo, int hi,
                         const string& errMsg) {
    while (true) {
        string s = readLine(prompt);
        if (s.empty()) return current;
        int v = 0;
        if (parseInt(s, v) && v >= lo && v <= hi) return v;
        cout << errMsg << "\n";
    }
}

static string promptTextKeep(const string& label, const string& current) {
    string s = readLine(label + "（回车保持：" + current + "）：");
    if (s.empty()) return current;
    return s;
}

static void printMenu() {
    cout << "\n======================================================\n";
    cout << padRight(" [1] 添加任务", 22) << padRight(" [2] 查看全部任务", 26)
         << "[3] 修改任务\n";
    cout << padRight(" [4] 删除任务", 22) << padRight(" [5] 标记完成/取消完成", 26)
         << "[6] 查询未完成与逾期\n";
    cout << padRight(" [7] 生成今日安排", 22) << padRight(" [8] 保存数据", 26)
         << "[9] 重新加载数据\n";
    cout << padRight(" [10] 贪心/背包对比", 22) << "[0] 退出\n";
    cout << "======================================================\n";
    cout << "请选择操作（0-10）：";
}

static void printLoadInfo(const LoadResult& lr, const TaskManager& manager) {
    int completed = 0;
    for (size_t i = 0; i < manager.tasks().size(); ++i) {
        if (manager.tasks()[i].completed()) ++completed;
    }
    int unfinished = static_cast<int>(manager.tasks().size()) - completed;
    if (!lr.fileFound) {
        cout << "数据文件 " << manager.file()
             << " 不存在：当前为空任务列表，添加任务后将自动创建并保存。\n";
    } else if (manager.tasks().empty() && lr.skipped == 0) {
        cout << "数据文件 " << manager.file() << " 为空：当前没有任务。\n";
    } else {
        cout << "已从 " << manager.file() << " 加载 " << lr.loaded << " 条任务（已完成 "
             << completed << " 条，未完成 " << unfinished << " 条）。\n";
    }
    if (lr.skipped > 0) {
        cout << "注意：数据文件中有 " << lr.skipped << " 行格式错误，已跳过。\n";
    }
}

static void printTaskHeader() {
    cout << padRight("编号", W_ID) << " " << padRight("课程", W_COURSE) << " "
         << padRight("任务内容", W_TITLE) << " " << padRight("截止日期", W_DATE) << " "
         << padRight("用时", W_DUR) << " " << padRight("重要", W_IMP) << " "
         << padRight("状态", W_STATUS) << "剩余天数\n";
}

static void printTaskRow(const Task& t, int today) {
    cout << padRight(to_string(t.id()), W_ID) << " "
         << padRight(truncateToWidth(t.course(), W_COURSE), W_COURSE) << " "
         << padRight(truncateToWidth(t.title(), W_TITLE), W_TITLE) << " "
         << padRight(t.deadline(), W_DATE) << " "
         << padRight(to_string(t.duration()) + "分钟", W_DUR) << " "
         << padRight(to_string(t.importance()), W_IMP) << " "
         << padRight(t.statusText(today), W_STATUS) << " "
         << t.remainingText(today) << "\n";
}

static void printPriorityHeader() {
    cout << padRight("编号", W_ID) << " " << padRight("课程", W_COURSE) << " "
         << padRight("任务内容", W_TITLE) << " " << padRight("截止日期", W_DATE) << " "
         << padRight("用时", W_DUR) << " " << padRight("重要", W_IMP) << " "
         << padRight("优先级", W_PRI) << " 剩余天数\n";
}

static void printPriorityRow(const Task& t, int today) {
    cout << padRight(to_string(t.id()), W_ID) << " "
         << padRight(truncateToWidth(t.course(), W_COURSE), W_COURSE) << " "
         << padRight(truncateToWidth(t.title(), W_TITLE), W_TITLE) << " "
         << padRight(t.deadline(), W_DATE) << " "
         << padRight(to_string(t.duration()) + "分钟", W_DUR) << " "
         << padRight(to_string(t.importance()), W_IMP) << " "
         << padRight(to_string(t.priority(today)), W_PRI) << " "
         << t.remainingText(today) << "\n";
}

static void handleAdd(TaskManager& manager) {
    string course;
    while (true) {
        course = readLine("请输入所属课程（输入 0 取消）：");
        if (course == "0") { cout << "已取消添加。\n"; return; }
        if (!course.empty()) break;
        cout << "课程名称不能为空，请重新输入。\n";
    }
    string title;
    while (true) {
        title = readLine("请输入任务内容：");
        if (!title.empty()) break;
        cout << "任务内容不能为空，请重新输入。\n";
    }
    string deadline;
    while (true) {
        deadline = readLine("请输入截止日期（YYYY-MM-DD）：");
        if (isValidDateString(deadline)) break;
        cout << "日期格式或日期无效（示例：2026-12-20），请重新输入。\n";
    }
    int duration = promptIntRange("请输入预计用时（分钟，1-600）：", 1, 600,
                                  "用时必须是 1-600 之间的整数，请重新输入。");
    int importance = promptIntRange("请输入重要程度（1-5）：", 1, 5,
                                    "重要程度必须是 1-5 之间的整数，请重新输入。");
    int dup = manager.findDuplicateId(course, title, deadline);
    if (dup != -1) {
        cout << "添加失败：已存在相同任务（编号 " << dup
             << "，课程、内容、截止日期均相同）。\n";
        return;
    }
    int id = manager.addTask(course, title, deadline, duration, importance);
    if (manager.save()) {
        cout << "添加成功：编号 " << id << "，已自动保存到 " << manager.file() << "。\n";
    } else {
        cout << "添加成功：编号 " << id << "，但保存失败，请检查文件权限。\n";
    }
}

static void handleViewAll(const TaskManager& manager, int today) {
    if (manager.tasks().empty()) {
        cout << "当前没有任务。\n";
        return;
    }
    cout << "全部任务（按编号排列）：\n";
    printTaskHeader();
    int completed = 0, overdue = 0, unfinishedTime = 0;
    for (size_t i = 0; i < manager.tasks().size(); ++i) {
        const Task& t = manager.tasks()[i];
        printTaskRow(t, today);
        if (t.completed()) ++completed;
        else {
            unfinishedTime += t.duration();
            if (t.isOverdue(today)) ++overdue;
        }
    }
    int total = static_cast<int>(manager.tasks().size());
    cout << "统计：共 " << total << " 条任务，已完成 " << completed << " 条，未完成 "
         << (total - completed) << " 条（其中已逾期 " << overdue
         << " 条）；未完成任务总用时 " << unfinishedTime << " 分钟。\n";
}

static void handleQuery(const TaskManager& manager, int today) {
    vector<Task> unfinished = Scheduler::sortedUnfinished(manager.tasks(), today);
    int overdue = 0, totalDuration = 0;
    for (size_t i = 0; i < unfinished.size(); ++i) {
        totalDuration += unfinished[i].duration();
        if (unfinished[i].isOverdue(today)) ++overdue;
    }
    cout << "未完成任务 " << unfinished.size() << " 项，总用时 " << totalDuration
         << " 分钟，其中已逾期 " << overdue << " 项。\n";
    if (unfinished.empty()) {
        cout << "当前没有未完成的任务。\n";
    } else {
        cout << "未完成任务列表（按优先级从高到低）：\n";
        printPriorityHeader();
        for (size_t i = 0; i < unfinished.size(); ++i)
            printPriorityRow(unfinished[i], today);
    }
    cout << "已逾期任务（" << overdue << " 项）：\n";
    if (overdue == 0) {
        cout << "  无。\n";
    } else {
        for (size_t i = 0; i < unfinished.size(); ++i) {
            const Task& t = unfinished[i];
            if (t.isOverdue(today)) {
                cout << "  编号 " << t.id() << " " << t.course() << " / " << t.title()
                     << "：截止 " << t.deadline() << "，已逾期 "
                     << -t.daysLeft(today) << " 天\n";
            }
        }
    }
}

static void handleModify(TaskManager& manager) {
    int id = promptId("请输入要修改的任务编号（0 取消）：");
    if (id == 0) { cout << "已取消修改。\n"; return; }
    Task* t = manager.findById(id);
    if (!t) { cout << "未找到编号为 " << id << " 的任务。\n"; return; }
    cout << "当前：编号 " << t->id() << "，" << t->course() << " / " << t->title()
         << "，截止 " << t->deadline() << "，用时 " << t->duration()
         << " 分钟，重要程度 " << t->importance() << "，"
         << (t->completed() ? "已完成" : "未完成") << "\n";
    string course = promptTextKeep("所属课程", t->course());
    string title = promptTextKeep("任务内容", t->title());
    string deadline;
    while (true) {
        deadline = readLine("截止日期（回车保持 " + t->deadline() + "）：");
        if (deadline.empty()) { deadline = t->deadline(); break; }
        if (isValidDateString(deadline)) break;
        cout << "日期无效，请重新输入。\n";
    }
    int duration = promptIntKeep("预计用时（分钟，回车保持 " + to_string(t->duration()) + "）：",
                                 t->duration(), 1, 600, "用时必须是 1-600 之间的整数，请重新输入。");
    int importance = promptIntKeep("重要程度（1-5，回车保持 " + to_string(t->importance()) + "）：",
                                   t->importance(), 1, 5, "重要程度必须是 1-5 之间的整数，请重新输入。");
    int dup = manager.findDuplicateId(course, title, deadline, id);
    if (dup != -1) {
        cout << "修改失败：已存在相同的任务记录（编号 " << dup << "）。\n";
        return;
    }
    manager.modifyTask(id, course, title, deadline, duration, importance);
    if (manager.save()) cout << "修改成功：编号 " << id << "，已自动保存。\n";
    else cout << "修改失败：数据保存到 " << manager.file() << " 时出错。\n";
}

static void handleDelete(TaskManager& manager) {
    int id = promptId("请输入要删除的任务编号（0 取消）：");
    if (id == 0) { cout << "已取消删除。\n"; return; }
    Task* t = manager.findById(id);
    if (!t) { cout << "未找到编号为 " << id << " 的任务。\n"; return; }
    cout << "任务 " << id << "：" << t->course() << " / " << t->title() << "，截止 "
         << t->deadline() << "\n";
    string ans = readLine("确认删除吗？（y/n）：");
    if (ans != "y" && ans != "Y") { cout << "已取消删除。\n"; return; }
    manager.removeTask(id);
    if (manager.save()) cout << "已删除编号 " << id << " 的任务，并保存数据。\n";
    else cout << "已删除任务，但保存失败，请检查文件权限。\n";
}

static void handleToggle(TaskManager& manager) {
    int id = promptId("请输入要标记完成/取消完成的任务编号（0 取消）：");
    if (id == 0) { cout << "已取消操作。\n"; return; }
    bool newState = false;
    if (!manager.toggleCompleted(id, newState)) {
        cout << "未找到编号为 " << id << " 的任务。\n";
        return;
    }
    if (manager.save()) {
        cout << "编号 " << id << " 的任务已" << (newState ? "标记为已完成" : "改回未完成")
             << "，并保存数据。\n";
    } else {
        cout << "状态已修改，但保存失败，请检查文件权限。\n";
    }
}

static void printSchedule(const string& date, int available, const ScheduleResult& res, int today) {
    cout << "\n今日安排（" << date << "，可用 " << available << " 分钟，按优先级从高到低）\n";
    if (res.scheduled.empty()) {
        cout << "  今天没有安排任何任务。\n";
    } else {
        cout << padRight("序号", 4) << " " << padRight("编号", 4) << " "
             << padRight("课程", W_COURSE) << " " << padRight("任务内容", W_TITLE) << " "
             << padRight("截止日期", W_DATE) << " " << padRight("用时", W_DUR) << " "
             << "优先级\n";
        for (size_t i = 0; i < res.scheduled.size(); ++i) {
            const Task& t = res.scheduled[i];
            cout << padRight(to_string(i + 1), 4) << " " << padRight(to_string(t.id()), 4) << " "
                 << padRight(truncateToWidth(t.course(), W_COURSE), W_COURSE) << " "
                 << padRight(truncateToWidth(t.title(), W_TITLE), W_TITLE) << " "
                 << padRight(t.deadline(), W_DATE) << " "
                 << padRight(to_string(t.duration()) + "分钟", W_DUR) << " "
                 << t.priority(today) << "\n";
        }
    }
    cout << "已安排 " << res.scheduled.size() << " 项，共 " << res.used
         << " 分钟，剩余 " << res.remaining << " 分钟。\n";
    if (!res.skipped.empty()) {
        cout << "未安排的任务（" << res.skipped.size() << " 项）：\n";
        for (size_t i = 0; i < res.skipped.size(); ++i) {
            const Task& t = res.skipped[i].first;
            cout << "  编号 " << t.id() << " " << t.course() << " / " << t.title()
                 << "：" << res.skipped[i].second << "\n";
        }
    } else if (!res.scheduled.empty()) {
        cout << "所有未完成任务均已安排。\n";
    }
}

static bool saveScheduleFile(const string& date, int available, const ScheduleResult& res, int today) {
    ofstream out("schedule.txt", ios::binary | ios::trunc);
    if (!out) return false;
    out << "学习任务安排结果\n";
    out << "生成日期：" << date << "，可用时间：" << available << " 分钟\n";
    out << "一、已安排任务（按优先级从高到低）\n";
    out << "序号|编号|课程|任务内容|截止日期|预计用时(分钟)|重要程度|优先级\n";
    for (size_t i = 0; i < res.scheduled.size(); ++i) {
        const Task& t = res.scheduled[i];
        out << (i + 1) << "|" << t.id() << "|" << t.course() << "|" << t.title() << "|"
            << t.deadline() << "|" << t.duration() << "|" << t.importance() << "|"
            << t.priority(today) << "\n";
    }
    out << "合计用时：" << res.used << " 分钟，剩余：" << res.remaining << " 分钟\n";
    out << "二、未安排任务\n";
    if (res.skipped.empty()) {
        out << "无\n";
    } else {
        out << "编号|课程|任务内容|截止日期|预计用时(分钟)|原因\n";
        for (size_t i = 0; i < res.skipped.size(); ++i) {
            const Task& t = res.skipped[i].first;
            out << t.id() << "|" << t.course() << "|" << t.title() << "|" << t.deadline()
                << "|" << t.duration() << "|" << res.skipped[i].second << "\n";
        }
    }
    out.flush();
    return out.good();
}

static void handleSchedule(const TaskManager& manager, int today, const string& date) {
    int available = promptIntRange("请输入今天可用于学习的时间（分钟，1-600）：", 1, 600,
                                   "可用时间必须是 1-600 之间的整数，请重新输入。");
    ScheduleResult res = Scheduler::greedyArrange(manager.tasks(), today, available);
    printSchedule(date, available, res, today);
    if (saveScheduleFile(date, available, res, today))
        cout << "安排结果已保存到 schedule.txt。\n";
    else
        cout << "安排结果保存失败：无法写入 schedule.txt。\n";
}

static void handleCompare(const TaskManager& manager, int today) {
    bool hasUnfinished = false;
    for (size_t i = 0; i < manager.tasks().size(); ++i)
        if (!manager.tasks()[i].completed()) { hasUnfinished = true; break; }
    if (!hasUnfinished) {
        cout << "当前没有未完成任务，无法进行对比。\n";
        return;
    }
    int available = promptIntRange("请输入对比使用的可用时间（分钟，1-600）：", 1, 600,
                                   "可用时间必须是 1-600 之间的整数，请重新输入。");
    ScheduleResult greedy = Scheduler::greedyArrange(manager.tasks(), today, available);
    int packTotal = 0;
    vector<Task> pack = Scheduler::knapsackSelect(manager.tasks(), today, available, packTotal);
    cout << "\n【贪心：按优先级依次选取】\n";
    if (greedy.scheduled.empty()) cout << "  未安排任何任务。\n";
    for (size_t i = 0; i < greedy.scheduled.size(); ++i) {
        const Task& t = greedy.scheduled[i];
        cout << "  编号 " << t.id() << " " << t.course() << " / " << t.title()
             << "（" << t.duration() << " 分钟，优先级 " << t.priority(today) << "）\n";
    }
    cout << "  总用时：" << greedy.used << " / " << available << " 分钟\n";
    cout << "【0/1 背包：在可用时间内使总用时最大】\n";
    if (pack.empty()) cout << "  未安排任何任务。\n";
    for (size_t i = 0; i < pack.size(); ++i) {
        const Task& t = pack[i];
        cout << "  编号 " << t.id() << " " << t.course() << " / " << t.title()
             << "（" << t.duration() << " 分钟，优先级 " << t.priority(today) << "）\n";
    }
    cout << "  总用时：" << packTotal << " / " << available << " 分钟\n";
    if (packTotal > greedy.used) {
        cout << "对比结论：背包方案总用时多 " << (packTotal - greedy.used)
             << " 分钟；贪心按优先级选择可能较早占用时间，错过更优组合。\n";
    } else if (packTotal == greedy.used) {
        cout << "对比结论：两种方案总用时相同，均为 " << packTotal
             << " 分钟；具体安排的任务可能不同。\n";
    } else {
        cout << "对比结论：贪心方案总用时多 " << (greedy.used - packTotal) << " 分钟。\n";
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    string dataFile = (argc > 1) ? argv[1] : "tasks.txt";
    cout << "========================================================\n";
    cout << "                学习任务安排系统\n";
    cout << "========================================================\n";
    cout << "数据文件：" << dataFile << "\n";
    TaskManager manager(dataFile);
    LoadResult lr = manager.load();
    printLoadInfo(lr, manager);

    string sysDate = systemDateString();
    string todayText;
    while (true) {
        todayText = readLine("请输入今天的日期（YYYY-MM-DD，直接回车使用系统日期 " + sysDate + "）：");
        if (todayText.empty()) todayText = sysDate;
        if (isValidDateString(todayText)) break;
        cout << "日期格式或日期无效（示例：2026-12-18），请重新输入。\n";
    }
    int today = dateToSerial(todayText);
    cout << "今天日期：" << todayText << "。\n";

    while (true) {
        printMenu();
        string choice = readLine("");
        if (choice == "0") {
            manager.save();
            cout << "已保存数据，程序结束。\n";
            break;
        } else if (choice == "1") {
            handleAdd(manager);
        } else if (choice == "2") {
            handleViewAll(manager, today);
        } else if (choice == "3") {
            handleModify(manager);
        } else if (choice == "4") {
            handleDelete(manager);
        } else if (choice == "5") {
            handleToggle(manager);
        } else if (choice == "6") {
            handleQuery(manager, today);
        } else if (choice == "7") {
            handleSchedule(manager, today, todayText);
        } else if (choice == "8") {
            if (manager.save())
                cout << "保存成功：共 " << manager.tasks().size() << " 条任务已写入 "
                     << manager.file() << "。\n";
            else
                cout << "保存失败：无法写入 " << manager.file() << "，请检查目录权限。\n";
        } else if (choice == "9") {
            LoadResult r = manager.load();
            printLoadInfo(r, manager);
            cout << "重新加载完成。\n";
        } else if (choice == "10") {
            handleCompare(manager, today);
        } else {
            cout << "无效的菜单选项，请输入 0-10 之间的数字。\n";
        }
    }
    return 0;
}
