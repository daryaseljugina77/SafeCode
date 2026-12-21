#include "../DataTransaction.h"
#include "../FileManager.h"
#include "../Progress.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;

int main() {
    const std::string folder = "transaction_test_data";
    fs::remove_all(folder);
    {
        FileManager files(folder);
        Progress progress(folder);
        std::string error;
        assert(files.createTasks(true, error));
        Task old{};
        assert(files.find(1, old, error));
        assert(progress.saveOnce(TaskResult{1, 1, 10}, error));

        // Изменение задания сбрасывает его результат
        Task changed = old;
        changed.question[0] = 'X';
        assert(DataTransaction::update(files, progress, 1, changed, error));
        Task read{};
        assert(files.find(1, read, error) && read.question[0] == 'X');
        TaskResult result{};
        error.clear();
        assert(!progress.hasResult(1, result, error) && error.empty());

        assert(progress.saveOnce(TaskResult{1, 1, 10}, error));
        assert(DataTransaction::update(files, progress, 1, changed, error));
        assert(progress.hasResult(1, result, error)); // При отсутствии изменений прогресс сохраняется
        assert(DataTransaction::remove(files, progress, 1, error));
        error.clear();
        assert(!files.find(1, read, error));
        error.clear();
        assert(!progress.hasResult(1, result, error));

        // Повреждённый прогресс блокирует изменение задания
        assert(progress.saveOnce(TaskResult{2, 1, 10}, error));
        {
            std::ofstream out(folder + "/progress.dat", std::ios::binary | std::ios::trunc);
            out << "bad";
        }
        error.clear();
        assert(!DataTransaction::remove(files, progress, 2, error));
        assert(files.find(2, read, error));
    }
    fs::remove_all(folder);
    {
        // Проверка восстановления после прерванной операции
        FileManager files(folder);
        Progress progress(folder);
        std::string error;
        assert(files.createTasks(true, error));
        assert(progress.saveOnce(TaskResult{1, 1, 10}, error));
        fs::copy_file(folder + "/tasks.dat", folder + "/tasks.dat.bak");
        fs::copy_file(folder + "/progress.dat", folder + "/progress.dat.bak");
        std::ofstream(folder + "/transaction.flag") << "1\n";
        assert(files.remove(1, error));
    }
    {
        FileManager recovered(folder);
        Progress progress(folder);
        std::string error;
        Task t{};
        TaskResult r{};
        assert(recovered.find(1, t, error));
        assert(progress.hasResult(1, r, error));
        assert(!fs::exists(folder + "/transaction.flag"));
    }
    fs::remove_all(folder);
    std::cout << "OK: изменение, удаление, защита от повреждения, восстановление\n";
}
