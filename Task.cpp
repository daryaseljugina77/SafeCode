#include "Task.h"
#include <cstring>
using namespace std;

static bool terminated(const char* s, size_t maxSize) {
    return memchr(s, '\0', maxSize) != nullptr;
}
static bool nonempty(const char* s, size_t maxSize) {
    return terminated(s, maxSize) && s[0] != '\0';
}

bool validateTask(const Task& t, string& error) {
    if (t.id <= 0) {
	    error = "Номер задания должен быть положительным";
	    return false;
    }
    if (t.topic < 1 || t.topic > 4) {
	    error = "номер темы должен быть от 1 до 4";
	    return false;
    }
    if (t.type != 1 && t.type != 2) {
	    error = "тип задания должен быть 1 или 2";
	    return false;
    }
    if (!nonempty(t.question, sizeof(t.question))) {
	    error = "Введите текст вопроса";
	    return false;
    }
    if (!terminated(t.code, sizeof(t.code)) || (t.type == 2 && t.code[0] == '\0')) {
        error = "Для задания с анализом кода заполните фрагмент C++";
	return false;
    }
    for (int i = 0; i < 4; ++i) {
        if (!nonempty(t.answers[i], sizeof(t.answers[i]))) {
            error = "Заполните вариант ответа № " + to_string(i + 1);
	    return false;
        }
    }
    if (t.correctAnswer < 1 || t.correctAnswer > 4) {
        error = "номер правильного ответа должен быть от 1 до 4";
	return false;
    }
    if (t.points != (t.type == 1 ? 10 : 15)) {
	    error = "неверное количество баллов";
	    return false;
    }
    if (!nonempty(t.explanation, sizeof(t.explanation))) {
	    error = "Введите пояснение к правильному ответу";
	    return false;
    }
    return true;
}

const char* topicName(int topic) {
    switch (topic) {
        case 1:
		return "Проверка входных данных";
        case 2:
		return "Безопасная работа с массивами";
        case 3:
		return "Безопасная работа с памятью";
        case 4:
		return "Защита данных и работа с файлами";
        default:
		return "Неизвестная тема";
    }
}
const char* typeName(int type) {
	return type == 1 ? "Теория" : "Анализ кода";
}

static void copyText(char* target, size_t size, const string& value) {
    if (value.size() >= size)
	    return;
    memcpy(target, value.c_str(), value.size());
}
Task makeTask(int id, int topic, int type, const string& question,
              const string& code, const string& a, const string& b,
              const string& c, const string& d, int correct,
              const string& explanation) {
    Task t{};
    t.id = id;
    t.topic = topic;
    t.type = type;
    copyText(t.question, sizeof(t.question), question);
    copyText(t.code, sizeof(t.code), code);
    const string choices[4] = {a, b, c, d};
    for (int i = 0; i < 4; ++i)
	    copyText(t.answers[i], sizeof(t.answers[i]), choices[i]);
    t.correctAnswer = correct;
    t.points = type == 1 ? 10 : 15;
    copyText(t.explanation, sizeof(t.explanation), explanation);
    return t;
}
