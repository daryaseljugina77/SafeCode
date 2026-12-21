#include "../SafeCodeService.h"
#include "../AuthService.h"
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>
#include <QDir>
#include <QStandardPaths>
#include <QFileInfo>
#include <QFont>
#include <QStringList>
#include <QByteArray>
#include <functional>
#include <exception>
#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>
using namespace std;

namespace {
QString qs(const string& s) { return QString::fromStdString(s); }
QString qs(const char* s) { return QString::fromUtf8(s); }
void message(QWidget* parent, QMessageBox::Icon icon, const QString& title, const QString& text) {
    QMessageBox dialog(icon, title, text, QMessageBox::NoButton, parent);
    dialog.addButton("Закрыть", QMessageBox::AcceptRole);
    dialog.exec();
}
void failure(QWidget* parent, const string& error) {
    message(parent, QMessageBox::Warning, "Не удалось выполнить действие", qs(error));
}
void notice(QWidget* parent, const QString& text) {
    message(parent, QMessageBox::Information, "SafeCode", text);
}
bool confirm(QWidget* parent, const QString& text) {
    QMessageBox dialog(QMessageBox::Question, "Подтверждение", text, QMessageBox::NoButton, parent);
    QPushButton* yes = dialog.addButton("Да", QMessageBox::YesRole);
    dialog.addButton("Нет", QMessageBox::NoRole);
    dialog.exec();
    return dialog.clickedButton() == yes;
}
QString askItem(QWidget* parent, const QString& title, const QString& label,
                const QStringList& items, bool* ok) {
    QInputDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setLabelText(label);
    dialog.setComboBoxItems(items);
    dialog.setComboBoxEditable(false);
    dialog.setOkButtonText("Выбрать");
    dialog.setCancelButtonText("Отмена");
    if (dialog.exec() == QDialog::Accepted) { *ok = true; return dialog.textValue(); }
    *ok = false;
    return {};
}
int askNumber(QWidget* parent, const QString& title, const QString& label,
              int value, int min, int max, bool* ok) {
    QInputDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setLabelText(label);
    dialog.setInputMode(QInputDialog::IntInput);
    dialog.setIntRange(min, max);
    dialog.setIntValue(value);
    dialog.setOkButtonText("Найти");
    dialog.setCancelButtonText("Отмена");
    if (dialog.exec() == QDialog::Accepted) { *ok = true; return dialog.intValue(); }
    *ok = false;
    return value;
}
void put(char* buffer, size_t limit, const QString& text) {
    QByteArray bytes = text.toUtf8();
    memset(buffer, 0, limit);
    memcpy(buffer, bytes.constData(), std::min(static_cast<size_t>(bytes.size()), limit - 1));
}
QString fullTask(const Task& t) {
    QString text = "Тема: " + qs(topicName(t.topic)) + "\n"
        + "Тип: " + qs(typeName(t.type)) + "\n\n" + qs(t.question) + "\n";
    if (t.type == 2) text += "\nФрагмент C++:\n" + qs(t.code) + "\n";
    for (int i = 0; i < 4; ++i)
        text += "\n" + QString::number(i + 1) + ". " + qs(t.answers[i]);
    return text;
}

bool authorize(QWidget* parent, AuthService& auth) {
    if (auth.needsSetup()) {
        QDialog setup(parent);
        setup.setWindowTitle("Первоначальная настройка SafeCode");
        QFormLayout form(&setup);
        QLineEdit pass, repeat;
        pass.setEchoMode(QLineEdit::Password);
        repeat.setEchoMode(QLineEdit::Password);
        form.addRow("Пароль (8–128 символов):", &pass);
        form.addRow("Повторите пароль:", &repeat);
        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        buttons.button(QDialogButtonBox::Ok)->setText("Продолжить");
        buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
        form.addRow(&buttons);
        QObject::connect(&buttons, &QDialogButtonBox::rejected, &setup, &QDialog::reject);
        QObject::connect(&buttons, &QDialogButtonBox::accepted, &setup, [&] {
            if (pass.text() != repeat.text()) { failure(&setup, "Пароли не совпадают"); return; }
            string error;
            if (!auth.registerPassword(pass.text().toStdString(), error)) { failure(&setup, error); return; }
            setup.accept();
        });
        if (setup.exec() != QDialog::Accepted) return false;
    }
    for (int attempt = 0; attempt < 3; ++attempt) {
        QDialog login(parent);
        login.setWindowTitle("Вход в SafeCode");
        QFormLayout form(&login);
        QLineEdit user("admin"), pass;
        pass.setEchoMode(QLineEdit::Password);
        form.addRow("Имя пользователя:", &user);
        form.addRow("Пароль:", &pass);
        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        buttons.button(QDialogButtonBox::Ok)->setText("Продолжить");
        buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
        form.addRow(&buttons);
        QObject::connect(&buttons, &QDialogButtonBox::rejected, &login, &QDialog::reject);
        QObject::connect(&buttons, &QDialogButtonBox::accepted, &login, &QDialog::accept);
        if (login.exec() != QDialog::Accepted) return false;
        string error;
        if (auth.verify(user.text().toStdString(), pass.text().toStdString(), error)) return true;
        failure(parent, error);
    }
    return false;
}

bool taskForm(QWidget* parent, Task& t, bool editing) {
    QDialog dialog(parent);
    dialog.setWindowTitle(editing ? "Изменить задание" : "Добавить задание");
    dialog.resize(640, 620);
    QVBoxLayout layout(&dialog);
    QWidget fields;
    QFormLayout form(&fields);
    QSpinBox id; id.setRange(1, 1000000); id.setValue(editing ? t.id : 21);
    id.setEnabled(!editing);
    QComboBox topic, type;
    for (int i = 1; i <= 4; ++i) topic.addItem(qs(topicName(i)), i);
    type.addItem("Теоретическое задание", 1);
    type.addItem("Анализ кода C++", 2);
    topic.setCurrentIndex(t.topic >= 1 && t.topic <= 4 ? t.topic - 1 : 0);
    type.setCurrentIndex(t.type == 2 ? 1 : 0);
    QTextEdit question, code, explanation;
    question.setPlainText(qs(t.question));
    code.setPlainText(qs(t.code));
    explanation.setPlainText(qs(t.explanation));
    question.setFixedHeight(68);
    code.setFixedHeight(90);
    explanation.setFixedHeight(68);
    QLineEdit answers[4];
    for (int i = 0; i < 4; ++i) answers[i].setText(qs(t.answers[i]));
    QComboBox correct;
    for (int i = 1; i <= 4; ++i) correct.addItem(QString::number(i), i);
    correct.setCurrentIndex(t.correctAnswer >= 1 && t.correctAnswer <= 4 ? t.correctAnswer - 1 : 0);
    form.addRow("Номер задания:", &id);
    form.addRow("Тема:", &topic);
    form.addRow("Тип:", &type);
    form.addRow("Вопрос:", &question);
    form.addRow("Фрагмент кода C++:", &code);
    for (int i = 0; i < 4; ++i)
        form.addRow("Вариант " + QString::number(i + 1) + ":", &answers[i]);
    form.addRow("Правильный вариант:", &correct);
    form.addRow("Пояснение:", &explanation);
    QLabel points("Баллы устанавливаются автоматически: 10 за теорию, 15 за анализ кода.");
    points.setWordWrap(true);
    layout.addWidget(&fields);
    layout.addWidget(&points);
    QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
    layout.addWidget(&buttons);
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        Task next{};
        next.id = id.value();
        next.topic = topic.currentData().toInt();
        next.type = type.currentData().toInt();
        next.correctAnswer = correct.currentData().toInt();
        next.points = next.type == 1 ? 10 : 15;
        const auto fits = [](const QString& text, size_t capacity) { return static_cast<size_t>(text.toUtf8().size()) < capacity; };
        if (!fits(question.toPlainText(), sizeof(next.question)) ||
            !fits(code.toPlainText(), sizeof(next.code)) ||
            !fits(explanation.toPlainText(), sizeof(next.explanation))) {
            failure(&dialog, "Один из текстов слишком длинный"); return;
        }
        for (int i = 0; i < 4; ++i)
            if (!fits(answers[i].text(), sizeof(next.answers[i]))) {
                failure(&dialog, "Вариант ответа слишком длинный"); return;
            }
        put(next.question, sizeof(next.question), question.toPlainText());
        put(next.code, sizeof(next.code), code.toPlainText());
        put(next.explanation, sizeof(next.explanation), explanation.toPlainText());
        for (int i = 0; i < 4; ++i) put(next.answers[i], sizeof(next.answers[i]), answers[i].text());
        string error;
        if (!validateTask(next, error)) { failure(&dialog, error); return; }
        t = next;
        dialog.accept();
    });
    return dialog.exec() == QDialog::Accepted;
}
}

class MainWindow : public QMainWindow {
    SafeCodeService& service;
    QTabWidget* tabs = nullptr;
    QTableWidget* table = nullptr;
    QLabel* summaryText = nullptr;
    QLabel* feedbackText = nullptr;
    QComboBox* topicChoice = nullptr;
    QComboBox* taskChoice = nullptr;
    QTextEdit* questionText = nullptr;
    QRadioButton* answers[4] = {nullptr, nullptr, nullptr, nullptr};
    vector<Task> shown;
    vector<Task> quizTasks;

    QPushButton* button(const QString& text, QHBoxLayout* row, const std::function<void()>& fn) {
        auto* b = new QPushButton(text);
        row->addWidget(b);
        connect(b, &QPushButton::clicked, this, fn);
        return b;
    }
    void showTasks(const vector<Task>& items) {
        shown = items;
        table->setRowCount(static_cast<int>(shown.size()));
        for (int i = 0; i < static_cast<int>(shown.size()); ++i) {
            const Task& t = shown[i];
            QString values[5] = {QString::number(t.id), qs(topicName(t.topic)),
                qs(typeName(t.type)), qs(t.question), QString::number(t.points)};
            for (int j = 0; j < 5; ++j) {
                auto* cell = new QTableWidgetItem(values[j]);
                cell->setFlags(cell->flags() & ~Qt::ItemIsEditable);
                table->setItem(i, j, cell);
            }
        }
    }
    int currentId() const {
        int row = table->currentRow();
        return row >= 0 && row < static_cast<int>(shown.size()) ? shown[row].id : 0;
    }
    void reload() {
        string error; vector<Task> items;
        if (!service.listTasks(items, error)) { failure(this, error); return; }
        showTasks(items);
        reloadQuiz();
        refreshSummary();
    }
    void reloadQuiz() {
        quizTasks.clear();
        taskChoice->clear();
        string error;
        vector<Task> items;
        if (!service.listTasks(items, error)) {
            questionText->setPlainText(qs(error)); return;
        }
        const int chosen = topicChoice->currentData().toInt();
        for (const Task& t : items) {
            if (t.topic != chosen) continue;
            quizTasks.push_back(t);
            taskChoice->addItem("Задание " + QString::number(t.id), t.id);
        }
        showQuiz();
    }
    void showQuiz() {
        const int id = taskChoice->currentData().toInt();
        auto it = find_if(quizTasks.begin(), quizTasks.end(), [id](const Task& t) { return t.id == id; });
        if (it == quizTasks.end()) {
            questionText->setPlainText("В этой теме пока нет заданий.");
            for (QRadioButton* radio : answers) radio->hide();
            if (feedbackText) feedbackText->clear();
            return;
        }
        QString content = qs(it->question);
        if (it->type == 2) content += "\n\nФрагмент кода C++:\n" + qs(it->code);
        questionText->setPlainText(content);
        for (int i = 0; i < 4; ++i) {
            answers[i]->setText(qs(it->answers[i]));
            answers[i]->setVisible(true);
        }
        if (feedbackText) feedbackText->clear();
        for (QRadioButton* radio : answers) {
            radio->setAutoExclusive(false);
            radio->setChecked(false);
        }
        for (QRadioButton* radio : answers) radio->setAutoExclusive(true);
    }
    void refreshSummary() {
        ProgressSummary summary; string error;
        if (!service.getSummary(summary, error)) { summaryText->setText(qs(error)); return; }
        QString text = "Пройдено заданий: " + QString::number(summary.completed) +
            "\nПравильных ответов: " + QString::number(summary.correct) +
            "\nНабрано баллов: " + QString::number(summary.points) +
            "\nТекущий уровень: " + qs(summary.level) + "\n\n";
        for (int i = 0; i < 4; ++i)
            text += qs(topicName(i + 1)) + ": " + QString::number(summary.completedByTopic[i]) + "\n";
        summaryText->setText(text);
    }
    void buildTasksTab() {
        auto* page = new QWidget;
        auto* box = new QVBoxLayout(page);
        auto* row = new QHBoxLayout;
        button("Создать файл", row, [this] {
            QStringList options{"Загрузить 20 готовых заданий", "Создать пустой набор заданий"};
            bool ok = false;
            QString choice = askItem(this, "Создание набора заданий", "Выберите способ создания:", options, &ok);
            if (!ok) return;
            if (service.taskFileExists()) { notice(this, "Файл заданий уже существует. Существующие данные не заменены."); return; }
            string error;
            if (!service.createTasks(choice == options[0], error)) failure(this, error);
            else { notice(this, "Файл заданий создан."); reload(); }
        });
        button("Обновить", row, [this] { reload(); });
        button("Добавить", row, [this] {
            Task t{};
            if (!taskForm(this, t, false)) return;
            string error;
            if (!service.addTask(t, error)) failure(this, error);
            else reload();
        });
        button("Изменить", row, [this] {
            int id = currentId();
            if (id == 0) { notice(this, "Сначала выберите задание в таблице."); return; }
            Task t{}; string error;
            if (!service.getTask(id, t, error)) { failure(this, error); return; }
            if (!taskForm(this, t, true)) return;
            if (!confirm(this, "Сохранить изменения? Результат прохождения этого задания будет сброшен.")) return;
            if (!service.updateTask(id, t, error)) failure(this, error);
            else reload();
        });
        button("Удалить", row, [this] {
            int id = currentId();
            if (!id) { notice(this, "Сначала выберите задание в таблице."); return; }
            if (!confirm(this, "Удалить выбранное задание и связанный результат прохождения?")) return;
            string error;
            if (!service.deleteTask(id, error)) failure(this, error);
            else reload();
        });
        box->addLayout(row);
        auto* row2 = new QHBoxLayout;
        button("Поиск по номеру", row2, [this] {
            bool ok = false;
            int id = askNumber(this, "Поиск задания", "Номер задания:", 1, 1, 1000000, &ok);
            if (!ok) return;
            Task t{}; string error;
            if (!service.getTask(id, t, error)) { failure(this, error); return; }
            showTasks(vector<Task>{t});
        });
        button("Сортировка", row2, [this] {
            QStringList columns{"По номеру", "По теме", "По баллам"};
            bool ok = false;
            QString field = askItem(this, "Сортировка", "Поле:", columns, &ok);
            if (!ok) return;
            QString order = askItem(this, "Сортировка", "Порядок:",
                QStringList{"По возрастанию", "По убыванию"}, &ok);
            if (!ok) return;
            vector<Task> items; string error;
            if (!service.sortTasks(columns.indexOf(field) + 1, order == "По возрастанию", items, error)) failure(this, error);
            else showTasks(items);
        });
        button("Фильтрация", row2, [this] {
            QStringList choices{"По теме", "По типу"};
            bool ok = false;
            QString choice = askItem(this, "Фильтрация", "Условие:", choices, &ok);
            if (!ok) return;
            int field = choices.indexOf(choice) + 1;
            int value = 1;
            if (field == 1) {
                QStringList topics;
                for (int i = 1; i <= 4; ++i) topics << qs(topicName(i));
                QString selected = askItem(this, "Фильтрация", "Тема:", topics, &ok);
                if (!ok) return;
                value = topics.indexOf(selected) + 1;
            } else {
                QStringList types{"Теория", "Анализ кода"};
                QString selected = askItem(this, "Фильтрация", "Тип:", types, &ok);
                if (!ok) return;
                value = types.indexOf(selected) + 1;
            }
            vector<Task> items; string error;
            if (!service.filterTasks(field, value, items, error)) failure(this, error);
            else showTasks(items);
        });
        button("Сформировать второй файл", row2, [this] {
            if (!confirm(this, "Отобрать в отдельный файл задания с анализом кода C++?")) return;
            string error; int count = 0;
            if (!service.createSelected(count, error)) failure(this, error);
            else notice(this, "Второй файл создан. Отобрано заданий: " + QString::number(count));
        });
        button("Просмотр второго файла", row2, [this] {
            vector<Task> items; string error;
            if (!service.listTasks(items, error, true)) failure(this, error);
            else showTasks(items);
        });
        box->addLayout(row2);
        table = new QTableWidget;
        table->verticalHeader()->setVisible(false);
        table->setColumnCount(5);
        table->setHorizontalHeaderLabels({"№", "Тема", "Тип", "Вопрос", "Баллы"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        box->addWidget(table);
        button("Полное описание выбранного задания", row2, [this] {
            int id = currentId();
            if (!id) { notice(this, "Выберите задание в таблице."); return; }
            int row = table->currentRow();
            if (row < 0 || row >= static_cast<int>(shown.size())) return;
            const Task& t = shown[row];
            notice(this, fullTask(t) + "\n\nПравильный вариант: " + QString::number(t.correctAnswer)
                   + "\nПояснение: " + qs(t.explanation));
        });
        tabs->addTab(page, "Банк заданий");
    }
    void buildQuizTab() {
        auto* page = new QWidget;
        auto* box = new QVBoxLayout(page);
        topicChoice = new QComboBox;
        for (int i = 1; i <= 4; ++i) topicChoice->addItem(qs(topicName(i)), i);
        taskChoice = new QComboBox;
        box->addWidget(new QLabel("Тема обучения:"));
        box->addWidget(topicChoice);
        box->addWidget(new QLabel("Выберите задание:"));
        box->addWidget(taskChoice);
        questionText = new QTextEdit;
        questionText->setReadOnly(true);
        box->addWidget(questionText);
        auto* group = new QGroupBox("Ваш ответ");
        auto* radioBox = new QVBoxLayout(group);
        for (int i = 0; i < 4; ++i) {
            answers[i] = new QRadioButton;
            answers[i]->setMinimumHeight(34);
            radioBox->addWidget(answers[i]);
        }
        box->addWidget(group);
        feedbackText = new QLabel;
        feedbackText->setWordWrap(true);
        feedbackText->setObjectName("feedback");
        box->addWidget(feedbackText);
        auto* nav = new QHBoxLayout;
        auto* submit = new QPushButton("Проверить ответ");
        auto* next = new QPushButton("Следующий вопрос →");
        nav->addWidget(submit);
        nav->addWidget(next);
        box->addLayout(nav);
        connect(next, &QPushButton::clicked, this, [this] {
            int index = taskChoice->currentIndex();
            if (index >= 0 && index + 1 < taskChoice->count()) taskChoice->setCurrentIndex(index + 1);
            else notice(this, "Это последнее задание в выбранной теме.");
        });
        connect(topicChoice, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { reloadQuiz(); });
        connect(taskChoice, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { showQuiz(); });
        connect(submit, &QPushButton::clicked, this, [this] {
            int answer = 0;
            for (int i = 0; i < 4; ++i) if (answers[i]->isChecked()) answer = i + 1;
            if (!answer) { notice(this, "Выберите один из четырёх вариантов ответа."); return; }
            int id = taskChoice->currentData().toInt();
            if (!id) return;
            string error; AnswerResult result;
            if (!service.submitAnswer(id, answer, result, error)) { failure(this, error); return; }
            QString msg = result.correct ? "Ответ верный!" : "Ответ неверный.";
            msg += "\nПравильный вариант: " + QString::number(result.correctAnswer);
            msg += "\nПояснение: " + qs(result.explanation);
            msg += result.repeated ? "\n\nЗадание уже выполнялось. Баллы повторно не начисляются."
                                   : "\n\nНачислено баллов: " + QString::number(result.earnedPoints);
            feedbackText->setText(msg);
            refreshSummary();
        });
        tabs->addTab(page, "Обучение");
    }
    void buildProgressTab() {
        auto* page = new QWidget;
        auto* box = new QVBoxLayout(page);
        summaryText = new QLabel;
        summaryText->setWordWrap(true);
        summaryText->setAlignment(Qt::AlignTop);
        summaryText->setMinimumHeight(220);
        box->addWidget(summaryText);
        auto* refresh = new QPushButton("Обновить прогресс");
        box->addWidget(refresh);
        connect(refresh, &QPushButton::clicked, this, [this] { refreshSummary(); });
        box->addStretch();
        tabs->addTab(page, "Мой прогресс");
    }
public:
    explicit MainWindow(SafeCodeService& core) : service(core) {
        setWindowTitle("SafeCode — обучение безопасному программированию");
        resize(1100, 740);
        auto* central = new QWidget;
        auto* outer = new QVBoxLayout(central);
        auto* heading = new QLabel("SafeCode");
        heading->setObjectName("heading");
        outer->addWidget(heading);
        outer->addWidget(new QLabel("Практикум по безопасному программированию на C++"));
        tabs = new QTabWidget;
        outer->addWidget(tabs);
        buildTasksTab();
        buildQuizTab();
        buildProgressTab();
        tabs->setCurrentIndex(1);
        setCentralWidget(central);
        setStyleSheet(R"(
            QWidget { font-family: 'DejaVu Sans', sans-serif; font-size: 13px; }
            QMainWindow { background: #f5f7fb; }
            QLabel#heading { font-size: 30px; font-weight: bold; color: #23395b; margin: 6px; }
            QPushButton { background: #315ca4; color: white; padding: 8px; border-radius: 6px; }
            QPushButton:hover { background: #254984; }
            QTabWidget::pane { border: 1px solid #dce3f0; background: white; }
            QTableWidget { background: white; }
            QRadioButton { padding: 5px 8px; }
            QLabel#feedback { background: #eaf3ff; border: 1px solid #c6dbf3;
                              border-radius: 7px; padding: 8px; color: #23395b; }
        )");
        if (service.taskFileExists()) reload();
        else {
            summaryText->setText("Для начала создайте файл заданий на вкладке «Банк заданий».");
            questionText->setText("Задания ещё не созданы.");
        }
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    // Данные хранятся отдельно от приложения
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!QDir().mkpath(folder)) {
        message(nullptr, QMessageBox::Critical, "SafeCode", "Не удалось создать каталог для хранения данных.");
        return 1;
    }
    try {
        SafeCodeService core(folder.toStdString());
        AuthService auth(folder.toStdString());
        if (!authorize(nullptr, auth)) return 0;
        MainWindow window(core);
        window.show();
        return app.exec();
    } catch (const std::exception& e) {
        message(nullptr, QMessageBox::Critical, "SafeCode", qs(e.what()));
        return 1;
    }
}
