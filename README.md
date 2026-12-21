# SafeCode

Графическое приложение на C++17 и Qt Widgets для обучения безопасному программированию.

## Сборка в Ubuntu

Необходимы CMake, компилятор C++17, Qt6 Widgets и OpenSSL (пакеты `cmake`, `build-essential`, `qt6-base-dev`, `libssl-dev`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
./build/safecode
```

При первом запуске задайте пароль пользователя `admin`. В банке заданий выберите «Создать файл» → «Загрузить 20 готовых заданий». Обучение и прогресс находятся на отдельных вкладках.

Данные хранятся в пользовательской папке, определяемой Qt (`QStandardPaths::AppDataLocation`): обычно `~/.local/share/safecode/`. В ней находятся `auth.dat`, `tasks.dat`, `progress.dat` и создаваемый по команде `selected.dat`. Не включайте рабочие `.dat` с учётными данными в архив исходного кода.

## Основные модули

- `gui/main.cpp` — окна Qt и обработчики пользовательских действий
- `SafeCodeService` — операции приложения, начисление баллов и уровни
- `AuthService` — проверка пароля с солью и PBKDF2-HMAC-SHA256
- `Task` и `Seed` — формат задания и 20 подготовленных примеров
- `FileManager` — чтение и изменение бинарных файлов
- `Progress` — результаты выполненных заданий
- `DataTransaction` — согласованное изменение задания и прогресса

Старая консольная точка входа исключена из поставки. GUI собирается CMake из перечисленных модулей.

## Docker

```bash
sudo docker build -t safecode:1.0 .
mkdir -p "$HOME/SafeCode_docker_test"
sudo docker run --rm --name safecode-gui \
  --user "$(id -u):$(id -g)" \
  -e DISPLAY="$DISPLAY" -e XDG_DATA_HOME=/data -e QT_QPA_PLATFORM=xcb \
  -v /tmp/.X11-unix:/tmp/.X11-unix:ro \
  -v "$HOME/SafeCode_docker_test:/data" \
  safecode:1.0
```

Для графического запуска требуется работающий X11/XWayland, `DISPLAY` и разрешённое подключение данного локального пользователя к X-серверу. Не используйте `xhost +` для предоставления доступа всем. Docker-образ не содержит рабочие пользовательские `.dat`.

## Тестирование логики без Qt

Запустите `bash tests/run_tests.sh` из корня проекта. Скрипт компилирует и запускает четыре теста: файловые операции, транзакции, сервис и авторизацию. Для них нужны `g++` и OpenSSL.

**Важно:** редактирование текста вопросов в `Seed.cpp` влияет на вновь создаваемые наборы заданий, но не перезаписывает существующий `tasks.dat`. Для проверки нового набора используйте отдельную пустую папку данных через `XDG_DATA_HOME`.
