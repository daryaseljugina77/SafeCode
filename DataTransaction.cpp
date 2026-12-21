#include "DataTransaction.h"
#include "FileManager.h"
#include "Progress.h"
#include <cstring>
#include <filesystem>
#include <fstream>

using namespace std;
namespace fs = std::filesystem;

namespace {
string tasks(const string& folder) { 
	return folder + "/tasks.dat"; }
string progressFile(const string& folder) { 
	return folder + "/progress.dat"; }
string marker(const string& folder) { 
	return folder + "/transaction.flag"; }

bool copyFile(const string& from, const string& to, string& error) {
    error_code ec;
    fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
    if (ec) { error = "Не удалось скопировать файл: " + ec.message(); 
	    return false; }
    return true;
}

bool prepare(const string& folder, string& error) {
    if (fs::exists(marker(folder))) {
        error = "Обнаружена незавершённая операция с данными";
        return false;
    }
    if (!copyFile(tasks(folder), tasks(folder) + ".bak", error)) 
	    return false;
    const bool hadProgress = fs::exists(progressFile(folder));
    if (hadProgress && !copyFile(progressFile(folder), progressFile(folder) + ".bak", error))
        return false;

    // Маркер создаём после резервных копий и до изменений
    const string tempMarker = marker(folder) + ".tmp";
    ofstream out(tempMarker, ios::trunc);
    if (!out) { error = "Не удалось создать журнал операции"; 
	    return false; }
    out << (hadProgress ? "1\n" : "0\n");
    out.flush();
    bool ok = static_cast<bool>(out);
    out.close();
    if (!ok || !out) {
        error = "Не удалось записать журнал операции";
        fs::remove(tempMarker);
        return false;
    }
    error_code ec;
    fs::rename(tempMarker, marker(folder), ec);
    if (ec) { error = "Не удалось активировать журнал: " + ec.message(); 
	    return false; }
    return true;
}

void cleanBackups(const string& folder) {
    error_code ec;
    fs::remove(tasks(folder) + ".bak", ec);
    fs::remove(progressFile(folder) + ".bak", ec);
}
}

bool DataTransaction::recover(const string& folder, string& error) {
    if (!fs::exists(marker(folder))) 
	    return true;
    ifstream in(marker(folder));
    char state = '\0';
    in >> state;
    if (!in || (state != '0' && state != '1')) {
        error = "Повреждён журнал незавершённой операции";
        return false;
    }
    if (!fs::exists(tasks(folder) + ".bak") ||
        (state == '1' && !fs::exists(progressFile(folder) + ".bak"))) {
        error = "Не найдены резервные копии для восстановления";
        return false;
    }

    // При ошибке восстановления оставляем маркер для следующего запуска
    if (!copyFile(tasks(folder) + ".bak", tasks(folder), error)) 
	    return false;
    if (state == '1') {
        if (!copyFile(progressFile(folder) + ".bak", progressFile(folder), error)) 
		return false;
    } else {
        error_code ec;
        fs::remove(progressFile(folder), ec);
        if (ec) { error = "Не удалось убрать незавершённый файл прогресса: " + ec.message(); 
		return false; }
    }
    error_code ec;
    fs::remove(marker(folder), ec);
    if (ec) { error = "Не удалось завершить восстановление: " + ec.message(); 
	    return false; }
    cleanBackups(folder);
    return true;
}

bool DataTransaction::apply(const FileManager& files, const Progress& progress,
                            int id, const Task* replacement, string& error) {
    const string folder = files.folder();
    Task previous{};
    if (!files.find(id, previous, error)) 
	    return false;
    if (replacement) {
        if (replacement->id != id) { error = "Нельзя менять номер задания"; 
		return false; }
        string why;
        if (!validateTask(*replacement, why)) { error = why; 
		return false; }
        if (memcmp(&previous, replacement, sizeof(Task)) == 0) return true;
    }

    // Проверяем прогресс до изменения задания
    if (!progress.validate(error)) return false;
    if (!prepare(folder, error)) return false;

    bool ok = replacement ? files.update(id, *replacement, error) : files.remove(id, error);
    if (ok) ok = progress.removeTaskResult(id, error);
    if (!ok) {
        const string failure = error;
        string recoveryError;
        if (!recover(folder, recoveryError))
            error = failure + "; восстановление не удалось: " + recoveryError;
        else error = failure + "; исходные данные восстановлены";
        return false;
    }
    // Удаляем маркер после успешного сохранения обоих файлов
    error_code ec;
    fs::remove(marker(folder), ec);
    if (ec) {
        error = "Данные записаны, но журнал не завершён: " + ec.message();
        // Восстанавливаем предыдущее состояние
        string recoveryError;
        if (!recover(folder, recoveryError)) error += "; восстановление: " + recoveryError;
        return false;
    }
    cleanBackups(folder);
    return true;
}

bool DataTransaction::update(const FileManager& files, const Progress& progress,
                             int id, const Task& task, string& error) {
    return apply(files, progress, id, &task, error);
}

bool DataTransaction::remove(const FileManager& files, const Progress& progress,
                             int id, string& error) {
    return apply(files, progress, id, nullptr, error);
}
