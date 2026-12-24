#include "Progress.h"
#include <filesystem>
#include <fstream>
using namespace std;
namespace fs = std::filesystem;

namespace {
struct Header {
	char magic[8];
	uint32_t version;
	uint32_t size; };
Header makeHeader() {
    Header h{{'S','C','P','R','O','G','1','\0'}, 1, sizeof(TaskResult)};
    return h;
}
bool correctHeader(const Header& h) {
    const Header expected = makeHeader();
    for (int i=0; i<8; ++i)
	    if (expected.magic[i] != h.magic[i])
		    return false;
    return h.version == expected.version && h.size == expected.size;
}
}
Progress::Progress(const string& folder) : path(folder + "/progress.dat") {}

bool Progress::iterate(const function<bool(const TaskResult&)>& fn, string& error) const {
    if (!fs::exists(path))
	    return true;
    ifstream in(path, ios::binary | ios::ate);
    if (!in) {
	    error = "Невозможно открыть файл прогресса";
	    return false;
    }
    streamoff bytes = in.tellg();
    if (bytes < static_cast<streamoff>(sizeof(Header)) ||
        (bytes - sizeof(Header)) % sizeof(TaskResult) != 0) {
        error = "Нарушен формат файла прогресса";
	return false;
    }
    in.seekg(0);
    Header h{};
    in.read(reinterpret_cast<char*>(&h), sizeof(h));
    if (!in || !correctHeader(h)) {
	    error = "Неверный заголовок файла прогресса";
	    return false;
    }
    TaskResult r{};
    while (in.read(reinterpret_cast<char*>(&r), sizeof(r))) {
        if (r.taskId <= 0 || (r.correct != 0 && r.correct != 1) ||
            (r.earnedPoints != 0 && r.earnedPoints != 10 && r.earnedPoints != 15) ||
            (r.correct == 0 && r.earnedPoints != 0) ||
            (r.correct == 1 && r.earnedPoints == 0)) {
            error = "Повреждённая запись прогресса";
	    return false;
        }
        if (!fn(r))
		break;
    }
    if (in.bad()) {
	    error = "Ошибка чтения прогресса";
	    return false;
    }
    return true;
}

bool Progress::validate(string& error) const {
    return iterate([](const TaskResult&) { return true; }, error);
}

bool Progress::eachResult(const function<bool(const TaskResult&)>& fn, string& error) const {
    error.clear();
    return iterate(fn, error);
}

bool Progress::hasResult(int taskId, TaskResult& result, string& error) const {
    bool found = false;
    bool ok = iterate([&](const TaskResult& r) {
        if (r.taskId == taskId) {
	result = r;
	found = true;
	return false;
	}
        return true;
    }, error);
    return ok && found;
}

bool Progress::saveOnce(const TaskResult& result, string& error) const {
    if (result.taskId <= 0 || (result.correct != 0 && result.correct != 1) ||
        (result.earnedPoints != 0 && result.earnedPoints != 10 && result.earnedPoints != 15) ||
        (result.correct == 0 && result.earnedPoints != 0) ||
        (result.correct == 1 && result.earnedPoints == 0)) {
        error = "Некорректный результат задания";
	return false;
    }
    bool existing = false;
    if (!iterate([&](const TaskResult& r) {
        if (r.taskId == result.taskId)
	existing = true;
        return true;
    }, error))
    return false;
    if (existing) {
	    error = "Результат задания уже сохранён";
	    return false;
    }
    // Сначала записываем результат во временный файл
    const bool newFile = !fs::exists(path);
    const string temp = path + ".tmp";
    ofstream out(temp, ios::binary | ios::trunc);
    if (!out) {
	    error = "Ошибка создания временного файла прогресса";
	    return false;
    }
    bool ok = true;
    if (newFile) {
        Header h = makeHeader();
        out.write(reinterpret_cast<const char*>(&h), sizeof(h));
    } else {
        ifstream in(path, ios::binary);
        if (!in) {
            error = "Ошибка открытия файла прогресса";
            out.close();
	    fs::remove(temp);
	    return false;
        }
        out << in.rdbuf();
        ok = !in.bad() && static_cast<bool>(out);
    }
    if (ok) {
        out.write(reinterpret_cast<const char*>(&result), sizeof(result));
        out.flush();
        ok = static_cast<bool>(out);
    }
    out.close();
    ok = ok && static_cast<bool>(out);
    if (!ok) {
	    error = "Ошибка записи прогресса";
	    fs::remove(temp);
	    return false;
    }
    error_code ec;
    fs::rename(temp, path, ec);
    if (ec) {
	    error = "Ошибка замены файла прогресса: " + ec.message();
	    fs::remove(temp);
	    return false;
    }
    return true;
}

bool Progress::removeTaskResult(int taskId, string& error) const {
    if (!fs::exists(path))
	    return true;
    if (!iterate([](const TaskResult&) { return true; }, error))
	    return false;
    const string tmp = path + ".tmp";
    ifstream in(path, ios::binary);
    ofstream out(tmp, ios::binary | ios::trunc);
    Header h{};
    in.read(reinterpret_cast<char*>(&h), sizeof(h));
    if (!in || !out) {
	    error = "Не удалось подготовить файл прогресса";
	    return false;
    }
    out.write(reinterpret_cast<const char*>(&h), sizeof(h));
    TaskResult r{};
    while (in.read(reinterpret_cast<char*>(&r), sizeof(r)))
        if (r.taskId != taskId) out.write(reinterpret_cast<const char*>(&r), sizeof(r));
    bool ok = in.eof();
    out.flush();
    ok = ok && static_cast<bool>(out);
    in.close();
    out.close();
    if (!ok || !out) {
	    error = "Ошибка изменения прогресса";
	    fs::remove(tmp);
	    return false;
    }
    error_code ec;
    fs::rename(tmp, path, ec);
    if (ec) {
	    error = "Не удалось сохранить прогресс: " + ec.message(); fs::remove(tmp);
	    return false;
    }
    return true;
}
