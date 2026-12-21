#ifndef SAFECODE_SERVICE_H
#define SAFECODE_SERVICE_H

#include "FileManager.h"
#include "Progress.h"
#include <array>
#include <string>
#include <vector>

// Операции с заданиями и прогрессом без зависимости от интерфейса
struct AnswerResult {
    bool correct = false;
    bool repeated = false;
    int earnedPoints = 0;
    int correctAnswer = 0;
    std::string explanation;
};

struct ProgressSummary {
    int completed = 0;
    int correct = 0;
    int points = 0;
    std::array<int, 4> completedByTopic{};
    std::string level;
};

class SafeCodeService {
    FileManager files;
    Progress progress;
public:
    explicit SafeCodeService(const std::string& dataFolder);
    bool createTasks(bool examples, std::string& error);
    bool listTasks(std::vector<Task>& out, std::string& error, bool selected = false) const;
    bool getTask(int id, Task& result, std::string& error) const;
    bool addTask(const Task& task, std::string& error);
    bool updateTask(int id, const Task& task, std::string& error);
    bool deleteTask(int id, std::string& error);
    bool createSelected(int& count, std::string& error);
    bool sortTasks(int field, bool ascending, std::vector<Task>& out, std::string& error) const;
    bool filterTasks(int field, int value, std::vector<Task>& out, std::string& error) const;
    bool submitAnswer(int id, int answer, AnswerResult& result, std::string& error);
    bool getSummary(ProgressSummary& summary, std::string& error) const;
    bool taskFileExists() const;
};
#endif
