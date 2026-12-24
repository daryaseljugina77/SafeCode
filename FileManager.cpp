#include "FileManager.h"
#include "Seed.h"
#include "DataTransaction.h"
#include <stdexcept>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <vector>
using namespace std;
namespace fs = std::filesystem;

namespace {
struct Header {
    char magic[8];
    uint32_t version;
    uint32_t size;
};
constexpr char TASK_MAGIC[8] = {'S','C','T','A','S','K','1','\0'};
Header header() { Header h{};
	for (int i=0; i<8; ++i)
		h.magic[i] = TASK_MAGIC[i];
	h.version=1;
	h.size=sizeof(Task);
	return h;
}
bool hasHeader(ifstream& in) {
    Header h{};
    in.read(reinterpret_cast<char*>(&h), sizeof(h));
    if (!in)
	    return false;
    for (int i=0; i<8; ++i)
	    if (h.magic[i] != TASK_MAGIC[i])
		    return false;
    return h.version == 1 && h.size == sizeof(Task);
}
bool writeHeader(ofstream& out) {
    Header h = header();
    out.write(reinterpret_cast<const char*>(&h), sizeof(h));
    return static_cast<bool>(out);
}
bool replaceFile(const string& tmp, const string& dest, string& error) {
    error_code ec;
    fs::rename(tmp, dest, ec);
    if (ec) {
	    error = "Не удалось заменить файл: " + ec.message();
	    fs::remove(tmp);
	    return false;
    }
    return true;
}
}
FileManager::FileManager(const string& directoryName)
    : directory(directoryName), tasksPath(directory + "/tasks.dat"),
      selectedPath(directory + "/selected.dat") {
    fs::create_directories(directory);
    string error;
    if (!DataTransaction::recover(directory, error))
        throw runtime_error("Не удалось восстановить данные: " + error);
}
const string& FileManager::folder() const {
	return directory;
}
const string& FileManager::taskFile() const {
	return tasksPath;
}
bool FileManager::taskFileExists() const {
	return fs::exists(tasksPath);
}

bool FileManager::inspect(const string& path, string& error, bool allowMissing) const {
    if (!fs::exists(path)) {
        if (allowMissing)
		return true;
        error = "Файл отсутствует: " + path;
	return false;
    }
    ifstream in(path, ios::binary | ios::ate);
    if (!in) {
	    error = "Не удаётся открыть файл: " + path;
	    return false;
    }
    streamoff bytes = in.tellg();
    if (bytes < static_cast<streamoff>(sizeof(Header)) ||
        (bytes - sizeof(Header)) % sizeof(Task) != 0) {
        error = "Неверный формат или неполная запись файла: " + path;
	return false;
    }
    in.seekg(0);
    if (!hasHeader(in)) {
	    error = "Неверный заголовок файла: " + path;
	    return false;
    }
    Task t{};
    while (in.read(reinterpret_cast<char*>(&t), sizeof(t))) {
        string why;
        if (!validateTask(t, why)) {
		error = "Повреждённая запись: " + why;
		return false;
	}
    }
    if (!in.eof()) {
	    error = "Ошибка чтения файла: " + path;
	    return false;
    }
    return true;
}

bool FileManager::createTasks(bool withExamples, string& error) const {
    if (fs::exists(tasksPath)) {
	    error = "Исходный файл уже существует. Перезапись запрещена.";
	    return false;
    }
    const string temp = tasksPath + ".tmp";
    ofstream out(temp, ios::binary | ios::trunc);
    if (!out || !writeHeader(out)) {
	    error = "Не удалось создать файл заданий";
	    return false;
    }
    if (withExamples) {
        vector<Task> sample = seedTasks();
        for (const Task& t : sample) {
            string why;
            if (!validateTask(t, why)) {
		    error = "Ошибка подготовленного задания: " + why; out.close(); fs::remove(temp);
		    return false;
	    }
            out.write(reinterpret_cast<const char*>(&t), sizeof(t));
        }
    }
    out.flush();
    bool ok = static_cast<bool>(out);
    out.close();
    if (!ok || !out) {
	    error = "Ошибка записи заданий"; fs::remove(temp);
	    return false;
    }
    return replaceFile(temp, tasksPath, error);
}

bool FileManager::eachTask(const function<bool(const Task&)>& callback, string& error, bool selected) const {
    const string& path = selected ? selectedPath : tasksPath;
    if (!inspect(path, error, false))
	    return false;
    ifstream in(path, ios::binary);
    if (!in || !hasHeader(in)) {
	    error = "Ошибка открытия файла";
	    return false;
    }
    Task t{};
    while (in.read(reinterpret_cast<char*>(&t), sizeof(t))) {
        if (!callback(t))
		break;
    }
    if (in.bad()) {
	    error = "Ошибка чтения записей";
	    return false;
    }
    return true;
}

bool FileManager::find(int id, Task& result, string& error) const {
    bool found = false;
    if (!eachTask([&](const Task& t) {
        if (t.id == id) {
	result = t;
	found = true;
	return false;
	}
        return true;
    }, error))
    return false;
    if (!found)
	    error = "Задание с указанным номером не найдено";
    return found;
}

bool FileManager::add(const Task& task, string& error) const {
    if (!inspect(tasksPath, error, false))
	    return false;
    string why;
    if (!validateTask(task, why)) {
	    error = why;
	    return false;
    }
    Task existing{};
    string lookupError;
    if (find(task.id, existing, lookupError)) {
	    error = "Задание с таким номером уже существует";
	    return false;
    }
    if (lookupError != "Задание с указанным номером не найдено") {
	    error = lookupError;
	    return false;
    }
    // Добавляем запись через временную копию файла
    const string temp = tasksPath + ".tmp";
    ifstream in(tasksPath, ios::binary);
    ofstream out(temp, ios::binary | ios::trunc);
    if (!in || !out) {
        error = "Не удалось подготовить временный файл";
        out.close();
        fs::remove(temp);
        return false;
    }
    out << in.rdbuf();
    bool ok = !in.bad() && static_cast<bool>(out);
    if (ok) {
        out.write(reinterpret_cast<const char*>(&task), sizeof(task));
        out.flush();
        ok = static_cast<bool>(out);
    }
    in.close();
    out.close();
    ok = ok && static_cast<bool>(out);
    if (!ok) {
        error = "Ошибка записи временного файла";
        fs::remove(temp);
        return false;
    }
    return replaceFile(temp, tasksPath, error);
}

bool FileManager::atomicCopy(const string& path,
    const function<bool(const Task&, Task&, bool&)>& modify, string& error) const {
    if (!inspect(path, error, false))
	    return false;
    const string temp = path + ".tmp";
    ifstream in(path, ios::binary);
    ofstream out(temp, ios::binary | ios::trunc);
    if (!in || !out || !hasHeader(in) || !writeHeader(out)) {
        error = "Ошибка подготовки временного файла";
	fs::remove(temp);
	return false;
    }
    Task original{};
    bool changed = false;
    while (in.read(reinterpret_cast<char*>(&original), sizeof(original))) {
        Task replacement = original;
        bool keep = true;
        if (!modify(original, replacement, keep)) {
            error = "Ошибка изменения записи";
	    in.close();
	    out.close();
	    fs::remove(temp);
	    return false;
        }
        if (!keep || replacement.id != original.id ||
            std::memcmp(&replacement, &original, sizeof(Task)) != 0)
		changed = true;
        if (keep)
		out.write(reinterpret_cast<const char*>(&replacement), sizeof(replacement));
        if (!out)
		break;
    }
    bool ok = in.eof() && static_cast<bool>(out);
    out.flush();
    ok = ok && static_cast<bool>(out);
    in.close();
    out.close();
    if (!ok) {
	    error = "Ошибка чтения или записи временного файла";
	    fs::remove(temp);
	    return false; }
    if (!changed) {
	    error = "Изменяемая запись не найдена";
	    fs::remove(temp);
	    return false; }
    return replaceFile(temp, path, error);
}

bool FileManager::update(int id, const Task& task, string& error) const {
    if (task.id != id) {
	    error = "Изменять ID существующего задания нельзя";
	    return false; }
    string why;
    if (!validateTask(task, why)) {
	    error = why;
	    return false; }
    Task previous{};
    if (!find(id, previous, error))
	    return false;
    if (std::memcmp(&previous, &task, sizeof(Task)) == 0) {
        // Запись уже совпадает с сохранённой
        return true;
    }
    return atomicCopy(tasksPath, [&](const Task& original, Task& next, bool&) {
        if (original.id == id) next = task;
        return true;
    }, error);
}
bool FileManager::remove(int id, string& error) const {
    return atomicCopy(tasksPath, [&](const Task& original, Task&, bool& keep) {
        if (original.id == id)
	keep = false;
        return true;
    }, error);
}

bool FileManager::createSelected(int& count, string& error) const {
    if (!inspect(tasksPath, error, false))
	    return false;
    const string temp = selectedPath + ".tmp";
    ofstream out(temp, ios::binary | ios::trunc);
    if (!out || !writeHeader(out)) {
	    error = "Ошибка создания второго файла";
	    return false;
    }
    count = 0;
    bool ok = eachTask([&](const Task& t) {
        if (t.type == 2) {
            out.write(reinterpret_cast<const char*>(&t), sizeof(t));
            ++count;
        }
        return static_cast<bool>(out);
    }, error);
    out.flush();
    ok = ok && static_cast<bool>(out);
    out.close();
    if (!ok || !out) {
	    if (error.empty())
		    error = "Ошибка записи второго файла";
	    fs::remove(temp);
	    return false;
    }
    return replaceFile(temp, selectedPath, error);
}
bool FileManager::validateSelected(string& error) const {
	return inspect(selectedPath, error, false);
}
