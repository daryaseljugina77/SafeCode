#ifndef TASK_H
#define TASK_H

#include <cstdint>
#include <string>

struct Task {
    std::int32_t id = 0;
    std::int32_t topic = 0;
    std::int32_t type = 0;
    char question[256] = {};
    char code[512] = {};
    char answers[4][128] = {};
    std::int32_t correctAnswer = 0;
    std::int32_t points = 0;
    char explanation[256] = {};
};

struct TaskResult {
    std::int32_t taskId = 0;
    std::int32_t correct = 0;
    std::int32_t earnedPoints = 0;
};

bool validateTask(const Task& task, std::string& error);
const char* topicName(int topic);
const char* typeName(int type);
Task makeTask(int id, int topic, int type, const std::string& question,
              const std::string& code, const std::string& a, const std::string& b,
              const std::string& c, const std::string& d, int correct,
              const std::string& explanation);

#endif
