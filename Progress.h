#ifndef PROGRESS_H
#define PROGRESS_H
#include "Task.h"
#include <functional>
#include <string>

class Progress {
private:
    std::string path;
    bool iterate(const std::function<bool(const TaskResult&)>& fn, std::string& error) const;
public:
    explicit Progress(const std::string& folder);
    bool validate(std::string& error) const;
    bool eachResult(const std::function<bool(const TaskResult&)>& fn, std::string& error) const;
    bool hasResult(int taskId, TaskResult& result, std::string& error) const;
    bool saveOnce(const TaskResult& result, std::string& error) const;
    bool removeTaskResult(int taskId, std::string& error) const;
};
#endif
