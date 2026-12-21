#include "../SafeCodeService.h"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;
int main() {
    const string dir = "service_test_data";
    fs::remove_all(dir);
    {
        SafeCodeService s(dir);
        string error;
        assert(s.createTasks(true, error));
        vector<Task> list;
        assert(s.listTasks(list, error) && list.size() == 20);
        assert(!s.createTasks(false, error));
        error.clear();
        Task task{};
        assert(s.getTask(1, task, error));
        assert(!s.getTask(999, task, error));
        assert(s.sortTasks(1, false, list, error) && list.front().id == 20);
        assert(s.filterTasks(2, 2, list, error) && list.size() == 8);
        int count=0;
        assert(s.createSelected(count, error) && count == 8);
        assert(s.listTasks(list, error, true) && list.size() == 8);
        AnswerResult a{};
        assert(!s.submitAnswer(1, 5, a, error));
        error.clear();
        assert(s.getTask(1, task, error));
        assert(s.submitAnswer(1, task.correctAnswer, a, error));
        assert(a.correct && a.earnedPoints == 10 && !a.repeated);
        assert(s.submitAnswer(1, task.correctAnswer, a, error));
        assert(a.repeated && a.earnedPoints == 0);
        ProgressSummary summary;
        assert(s.getSummary(summary, error));
        assert(summary.completed == 1 && summary.correct == 1 && summary.points == 10);
        assert(s.deleteTask(1, error));
        assert(s.getSummary(summary, error) && summary.completed == 0);
        assert(s.getTask(2, task, error));
        task.question[0] = 'Q';
        assert(s.updateTask(2, task, error));
        assert(s.getTask(2, task, error) && task.question[0] == 'Q');
    }
    fs::remove_all(dir);
    cout << "OK: service tests\n";
}
