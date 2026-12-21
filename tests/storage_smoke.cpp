// Проверка основных файловых операций
#include "../FileManager.h"
#include "../Progress.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
namespace fs = std::filesystem;
int main() {
    const std::string folder = "storage_smoke_data";
    fs::remove_all(folder);
    FileManager files(folder);
    Progress progress(folder);
    std::string error;
    assert(files.createTasks(true, error));
    int count = 0;
    assert(files.eachTask([&](const Task&) { ++count; return true; }, error));
    assert(count == 20);
    Task original{};
    assert(files.find(1, original, error));
    TaskResult result{1, 1, original.points};
    assert(progress.saveOnce(result, error));
    assert(!progress.saveOnce(result, error));  // Повтор не сохраняется
    TaskResult read{};
    error.clear();
    assert(progress.hasResult(1, read, error) && read.earnedPoints == result.earnedPoints);
    error.clear();
    assert(files.update(1, original, error)); // Идентичное обновление допустимо
    error.clear();
    assert(progress.hasResult(1, read, error));
    Task another = original;
    another.id = 101;
    assert(files.add(another, error));
    Task found{};
    assert(files.find(101, found, error));
    error.clear();
    assert(files.remove(101, error));
    error.clear();
    assert(!files.find(101, found, error));
    assert(progress.removeTaskResult(1, error));
    error.clear();
    assert(!progress.hasResult(1, read, error));
    int selected = 0;
    error.clear();
    assert(files.createSelected(selected, error) && selected == 8);
    fs::remove_all(folder);
    std::cout << "OK: создание, чтение, добавление, поиск, обновление, "
                 "удаление, прогресс и второй файл\n";
    return 0;
}
