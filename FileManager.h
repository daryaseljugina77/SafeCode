#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H
#include "Task.h"
#include <functional>
#include <string>

class FileManager {
private:
    std::string directory;
    std::string tasksPath;
    std::string selectedPath;
    bool inspect(const std::string& path, std::string& error, bool allowMissing) const;
    bool atomicCopy(const std::string& path,
                    const std::function<bool(const Task&, Task&, bool&)>& modify,
                    std::string& error) const;
public:
    explicit FileManager(const std::string& directoryName = "data");
    const std::string& taskFile() const;
    bool taskFileExists() const;
    bool createTasks(bool withExamples, std::string& error) const;
    bool eachTask(const std::function<bool(const Task&)>& callback, std::string& error,
                  bool selected = false) const;
    bool find(int id, Task& result, std::string& error) const;
    bool add(const Task& task, std::string& error) const;
    bool update(int id, const Task& task, std::string& error) const;
    bool remove(int id, std::string& error) const;
    bool createSelected(int& count, std::string& error) const;
    bool validateSelected(std::string& error) const;
    const std::string& folder() const;
};
#endif
