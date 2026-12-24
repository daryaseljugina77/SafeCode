#include "SafeCodeService.h"
#include "DataTransaction.h"
#include <algorithm>

using namespace std;

SafeCodeService::SafeCodeService(const string& folder) : files(folder), progress(folder) {}

bool SafeCodeService::taskFileExists() const {
	return files.taskFileExists();
}
bool SafeCodeService::createTasks(bool examples, string& error) {
    error.clear();
    return files.createTasks(examples, error);
}
bool SafeCodeService::listTasks(vector<Task>& out, string& error, bool selected) const {
    out.clear();
    error.clear();
    if (!files.eachTask([&](const Task& t) {
			    out.push_back(t);
			    return true;
			    }, error, selected)) {
	    out.clear();
        return false;
    }
    return true;
}
bool SafeCodeService::getTask(int id, Task& result, string& error) const {
    error.clear();
    if (id < 1) {
	    error = "Номер задания должен быть положительным";
	    return false; }
    return files.find(id, result, error);
}
bool SafeCodeService::addTask(const Task& task, string& error) {
    error.clear();
    return files.add(task, error);
}
bool SafeCodeService::updateTask(int id, const Task& task, string& error) {
    error.clear();
    return DataTransaction::update(files, progress, id, task, error);
}
bool SafeCodeService::deleteTask(int id, string& error) {
    error.clear();
    return DataTransaction::remove(files, progress, id, error);
}
bool SafeCodeService::createSelected(int& count, string& error) {
    error.clear();
    return files.createSelected(count, error);
}
bool SafeCodeService::sortTasks(int field, bool ascending, vector<Task>& out, string& error) const {
    if (field < 1 || field > 3) {
	    error = "Неверное поле сортировки";
	    return false;
    }
    if (!listTasks(out, error))
	    return false;
    sort(out.begin(), out.end(), [&](const Task& a, const Task& b) {
        int x = field == 1 ? a.id : field == 2 ? a.topic : a.points;
        int y = field == 1 ? b.id : field == 2 ? b.topic : b.points;
        if (x != y)
	return ascending ? x < y : x > y;
        return a.id < b.id;
    });
    return true;
}
bool SafeCodeService::filterTasks(int field, int value, vector<Task>& out, string& error) const {
    out.clear();
    error.clear();
    if ((field != 1 && field != 2) ||
        (field == 1 && (value < 1 || value > 4)) ||
        (field == 2 && (value < 1 || value > 2))) {
        error = "Неверное условие отбора";
	return false;
    }
    if (!files.eachTask([&](const Task& t) {
        if ((field == 1 ? t.topic : t.type) == value)
	out.push_back(t);
        return true;
    }, error)) {
	    out.clear();
        return false;
    }
    return true;
}
bool SafeCodeService::submitAnswer(int id, int answer, AnswerResult& result, string& error) {
    result = AnswerResult{};
    error.clear();
    if (answer < 1 || answer > 4) {
	    error = "Номер ответа должен быть от 1 до 4";
	    return false;
    }
    Task task{};
    if (!getTask(id, task, error))
	    return false;
    TaskResult previous{};
    bool hadResult = progress.hasResult(id, previous, error);
    if (!error.empty())
	    return false;
    result.correct = answer == task.correctAnswer;
    result.correctAnswer = task.correctAnswer;
    result.explanation = task.explanation;
    result.repeated = hadResult;

    // Повторное прохождение не меняет прогресс
    if (hadResult) return true;
    TaskResult record{};
    record.taskId = id;
    record.correct = result.correct ? 1 : 0;
    record.earnedPoints = result.correct ? task.points : 0;
    if (!progress.saveOnce(record, error))
	    return false;
    result.earnedPoints = record.earnedPoints;
    return true;
}
bool SafeCodeService::getSummary(ProgressSummary& summary, string& error) const {
    summary = ProgressSummary{};
    error.clear();
    if (!progress.eachResult([&](const TaskResult& r) {
        Task t{};
	string lookupError;
        if (!files.find(r.taskId, t, lookupError)) {
            error = "Результат ссылается на отсутствующее или повреждённое задание: " + lookupError;
            return false;
        }
        ++summary.completed;
        summary.correct += r.correct;
        summary.points += r.earnedPoints;
        ++summary.completedByTopic[t.topic - 1];
        return true;
    }, error))
    return false;
    if (!error.empty())
	    return false;
    summary.level = summary.points < 60 ? "Начинающий разработчик" :
                    summary.points < 120 ? "Уверенный новичок" :
                    summary.points < 180 ? "Практикующий разработчик" :
                                           "Специалист по безопасному программированию";
    return true;
}
