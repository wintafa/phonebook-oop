# Телефонный справочник

Курсовая работа по ООП: C++17, консоль, Qt Widgets, файл и PostgreSQL.

Исходное задание: https://docs.google.com/document/d/1FWagBMwmQerxwtdG2TFhHS1zN1_f2OkLmIbTwsb0HRs/edit

Разработка состоит из трёх последовательных этапов:

| Ветка | Содержание | База Pull Request |
|---|---|---|
| `task/0-architecture` | Назначение классов и структура проекта | `main` |
| `task/1-console` | Консоль, проверки, поиск, сортировка, файл | `task/0-architecture` |
| `task/2-qt-postgresql` | Qt, PostgreSQL, выбор хранилища, отчёт | `task/1-console` |

Репозиторий: https://github.com/wintafa/phonebook-oop. Полная программа находится в ветке `task/2-qt-postgresql`. В `main` оставлена начальная точка: этапы ещё не приняты и не слиты.

Созданы и оставлены открытыми три Pull Request: [архитектура #1](https://github.com/wintafa/phonebook-oop/pull/1), [консоль #2](https://github.com/wintafa/phonebook-oop/pull/2), [Qt и PostgreSQL #3](https://github.com/wintafa/phonebook-oop/pull/3). Не закрывайте их до принятия преподавателем. Подробнее: `docs/SUBMISSION.md`.

Отчёт: [PDF](report/report.pdf), [редактируемый DOCX](report/report.docx). Титульный лист заполнен: Лебедев Герман Геннадьевич, группа 5130203/50202, СПбПУ Петра Великого, преподаватель Йовановски Ненад.

Архитектура: `docs/ARCHITECTURE.md`.

## Быстрый запуск

Все команды выполняются из корня проекта. Полная инструкция для macOS, Windows и Linux: `docs/BUILD.md`.

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/phonebook_gui --config config/file.conf
```

В Windows с Visual Studio используйте `build/Release/phonebook_gui.exe`. Консоль: `./build/phonebook_cli data/contacts.pb`.

Зависимости полной сборки: C++17, CMake 3.21+, ICU, Qt 6.4+ Widgets/Test и libpq. Сервер PostgreSQL нужен только для режима `storage=postgres`. Тест PostgreSQL без переменной `PHONEBOOK_TEST_DSN` явно пропускается; остальные проверки не требуют сервера.

Сборка только консоли, без Qt и PostgreSQL:

```sh
cmake -S . -B build-console -DPHONEBOOK_BUILD_GUI=OFF -DPHONEBOOK_WITH_POSTGRES=OFF
cmake --build build-console --config Release
```

## Возможности

* Добавление, удаление и редактирование всех полей контакта.
* Любое количество номеров с типами «рабочий», «домашний», «служебный».
* Проверка ФИО, email, телефонов, адреса и дат; Unicode и кириллица.
* Поиск по семи полям одновременно, без учёта регистра; сортировка в обоих направлениях.
* Одинаковое ядро и формат файлов для консоли и Qt.
* PostgreSQL через libpq: две связанные таблицы, SQL-параметры, транзакции.
* Выбор хранения в конфигурации при запуске Qt. При недоступной БД программа сообщает об ошибке.

Программа предназначена для одного пользователя и одного работающего экземпляра. Переключение конфигурации выбирает другое хранилище; автоматический перенос контактов между файлом и БД не выполняется.

## Что открыть для изучения

| Файл | Содержание |
|---|---|
| `docs/ARCHITECTURE.md` | Структура классов и решения по ООП |
| `docs/BUILD.md` | Установка зависимостей, запуск, PostgreSQL |
| `docs/DEFENSE.md` | Объяснение кода и сценарий защиты |
| `docs/SUBMISSION.md` | Ветки, Pull Request и сдача отчёта |
| `docs/TEST_RESULTS.txt` | Результат фактического прогона тестов |

![Окно справочника с тестовыми контактами](docs/images/main-window.png)
