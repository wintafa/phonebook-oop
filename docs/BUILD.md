# Сборка и запуск

Проверено 17.12.2026 на macOS arm64: AppleClang 17, CMake 4.2.3, Qt 6.12.1, ICU 79.1, PostgreSQL 16.14. Windows и Linux в этой среде не запускались; ниже приведены команды для тех же зависимостей.

## macOS

Установите инструменты разработчика Apple и Homebrew, если их ещё нет. Затем:

```sh
HOMEBREW_NO_INSTALL_CLEANUP=1 brew install cmake qtbase icu4c@79 postgresql@16
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)" \
  -DICU_ROOT="$(brew --prefix icu4c@79)" \
  -DPostgreSQL_ROOT="$(brew --prefix postgresql@16)"
cmake --build build -j 4
ctest --test-dir build --output-on-failure
./build/phonebook_gui --config config/file.conf
```

Или после установки зависимостей запустите `./scripts/run-macos.sh`. Скрипт собирает проект и запускает Qt с файловым хранилищем. Путь к другой конфигурации можно передать первым аргументом.

## Windows, Visual Studio и Qt Creator

Используйте совместимые 64-битные MSVC-сборки всех библиотек. Установите Visual Studio 2022 с компонентом «Разработка классических приложений на C++», CMake и Qt 6 для MSVC 2022 x64. В Qt Creator откройте `CMakeLists.txt` и выберите соответствующий Desktop Kit.

ICU и libpq можно установить через vcpkg:

```powershell
C:\vcpkg\vcpkg.exe install icu:x64-windows libpq:x64-windows
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake `
  -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/msvc2022_64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Замените пути на свои. В Qt Creator задайте эти же `CMAKE_TOOLCHAIN_FILE` и `CMAKE_PREFIX_PATH` при первой конфигурации. Не смешивайте MinGW и MSVC.

Для запуска вне Qt Creator добавьте каталоги `bin` Qt, ICU и libpq в `PATH`, либо используйте `windeployqt` и скопируйте DLL зависимостей. Пример для текущего окна PowerShell:

```powershell
$env:PATH = "C:\Qt\6.12.1\msvc2022_64\bin;C:\vcpkg\installed\x64-windows\bin;" + $env:PATH
.\build\Release\phonebook_gui.exe --config config/file.conf
```

## Linux, Debian / Ubuntu

```sh
sudo apt install build-essential cmake qt6-base-dev libicu-dev libpq-dev postgresql
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure
./build/phonebook_gui --config config/file.conf
```

## Консоль без Qt и без PostgreSQL

```sh
cmake -S . -B build-console -DPHONEBOOK_BUILD_GUI=OFF -DPHONEBOOK_WITH_POSTGRES=OFF
cmake --build build-console --config Release
ctest --test-dir build-console -C Release --output-on-failure
./build-console/phonebook_cli data/contacts.pb
```

При необходимости задайте `ICU_ROOT`. В Windows EXE будет в подкаталоге `Release`. ICU необходима и консоли: она проверяет Unicode-регулярные выражения, не связывая ядро с Qt.

## Запуск PostgreSQL через Docker Compose

Docker должен быть установлен и запущен. Придумайте пароль для локальной учебной БД; не коммитьте его.

```sh
export PHONEBOOK_DB_PASSWORD='ваш-пароль'
docker compose up -d
export PGPASSWORD="$PHONEBOOK_DB_PASSWORD"
./build/phonebook_gui --config config/postgres.conf
```

PowerShell:

```powershell
$env:PHONEBOOK_DB_PASSWORD = 'ваш-пароль'
docker compose up -d
$env:PGPASSWORD = $env:PHONEBOOK_DB_PASSWORD
.\build\Release\phonebook_gui.exe --config config/postgres.conf
```

Сервис доступен только на `127.0.0.1:5432`. Если порт занят другой PostgreSQL, измените публикацию порта в `compose.yaml` и `port` в конфигурации. Данные хранятся в Docker volume `phonebook_pgdata`; `docker compose down` останавливает сервис и сохраняет volume. Таблицы создаются при первом запуске приложения.

Для уже установленной PostgreSQL создайте отдельную базу `phonebook` и роль `phonebook` с правами на создание таблиц в её схеме. Обновите `postgres_dsn` в копии конфигурации `config/local.conf`. Пароль задайте через стандартные средства libpq (`PGPASSWORD`, `.pgpass`) либо `PHONEBOOK_PG_DSN`. Приложение использует libpq напрямую и не требует плагина Qt QPSQL.

## Проверки

```sh
ctest --test-dir build --output-on-failure
```

Чтобы проверить реальную PostgreSQL, передайте строку подключения к доступной учебной базе:

```sh
export PHONEBOOK_TEST_DSN='host=127.0.0.1 port=5432 dbname=phonebook user=phonebook connect_timeout=5'
ctest --test-dir build -R postgres --output-on-failure
```

Тест создаёт уникальную схему `phonebook_test_...`, работает только внутри неё и удаляет её по завершении. Рабочие таблицы приложения не используются. Роль должна иметь право `CREATE` в базе. Без `PHONEBOOK_TEST_DSN` этот тест получает статус `Skipped`, а не `Passed`. Qt-тест работает через платформу `offscreen`, без ручного нажатия кнопок.

## Типичные ошибки

* **ICU / Qt / PostgreSQL not found:** укажите пути CMake и проверьте архитектуру библиотек.
* **DLL not found в Windows:** задайте PATH к совместимым DLL, используйте Release-зависимости для Release-сборки.
* **Не найдена конфигурация:** запускайте из корня проекта или передайте абсолютный путь через `--config`.
* **БД недоступна:** проверьте сервер, порт, имя базы, роль и пароль. Проверьте соединение через `psql`; файл не заменяет БД автоматически.
* **Ошибка формата файла:** восстановите корректную копию. Программа не перезаписывает повреждённый файл пустым списком.

## Документация библиотек

* Qt и CMake: https://doc.qt.io/qt-6/cmake-get-started.html
* Поиск ICU в CMake: https://cmake.org/cmake/help/latest/module/FindICU.html
* PostgreSQL libpq: https://www.postgresql.org/docs/16/libpq.html
