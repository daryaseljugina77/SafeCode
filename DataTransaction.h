#ifndef DATA_TRANSACTION_H
#define DATA_TRANSACTION_H

#include "Task.h"
#include <string>

class FileManager;
class Progress;

// Изменение задания и прогресса с восстановлением при сбое
class DataTransaction {
public:
    static bool recover(const std::string& folder, std::string& error);
    static bool update(const FileManager& files, const Progress& progress,
                       int id, const Task& task, std::string& error);
    static bool remove(const FileManager& files, const Progress& progress,
                       int id, std::string& error);
private:
    static bool apply(const FileManager& files, const Progress& progress,
                      int id, const Task* replacement, std::string& error);
};
#endif
