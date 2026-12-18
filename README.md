# Телефонный справочник

Курсовая работа по дисциплине «Объектно-ориентированное программирование».

Лебедев Герман Геннадьевич, группа 5130203/50202, СПбПУ Петра Великого.

Программа на C++17: консольная версия и интерфейс Qt Widgets. Контакты хранятся в текстовом файле или PostgreSQL. У контакта можно указать ФИО, адрес, дату рождения, email и несколько телефонов. Поддерживаются редактирование, удаление, поиск по нескольким полям и сортировка.

**[Исходный код полной версии](https://github.com/wintafa/phonebook-oop/tree/task/2-qt-postgresql)**

**[Отчёт PDF](https://github.com/wintafa/phonebook-oop/blob/task/2-qt-postgresql/report/report.pdf)**

## Этапы работы

| Задача | Ветка | Pull Request |
|---|---|---|
| 0. Классы и структура программы | `task/0-architecture` | [#1](https://github.com/wintafa/phonebook-oop/pull/1) |
| 1. Консоль и хранение в файле, без Qt | `task/1-console` | [#2](https://github.com/wintafa/phonebook-oop/pull/2) |
| 2. Qt, PostgreSQL и выбор хранилища | `task/2-qt-postgresql` | [#3](https://github.com/wintafa/phonebook-oop/pull/3) |

По условию задания PR остаются открытыми до приёмки. В `main` размещена эта страница; программа находится в ветках соответствующих задач.

## Сборка и запуск

Для полной версии нужны C++17, CMake 3.21+, ICU, Qt 6.4+ и libpq. Для графических тестов используется Qt Test. Сервер PostgreSQL нужен при выборе хранения в БД.

```sh
git clone --branch task/2-qt-postgresql https://github.com/wintafa/phonebook-oop.git
cd phonebook-oop
```

В macOS после установки зависимостей:

```sh
./scripts/run-macos.sh
```

Команды установки, сборки для других ОС и настройки PostgreSQL: [инструкция запуска](https://github.com/wintafa/phonebook-oop/blob/task/2-qt-postgresql/docs/BUILD.md).

Для сборки консоли без Qt и PostgreSQL:

```sh
cmake -S . -B build-console -DPHONEBOOK_BUILD_GUI=OFF -DPHONEBOOK_WITH_POSTGRES=OFF
cmake --build build-console --config Release
./build-console/phonebook_cli data/contacts.pb
```

В Windows исполняемый файл находится в `build-console/Release/phonebook_cli.exe`. При необходимости пути к библиотекам передаются в CMake, как описано в инструкции запуска.

## Устройство программы

Консоль и Qt используют одно ядро. Хранилище передаётся сервису через `IContactRepository`; для Qt его реализация выбирается конфигурацией.

```mermaid
classDiagram
    MainWindow --> PhoneBookService
    MainWindow --> ContactDialog
    PhoneBookService --> Validator
    PhoneBookService --> IContactRepository
    IContactRepository <|-- FileContactRepository
    IContactRepository <|-- PostgresContactRepository
    PhoneBookService o-- Contact
    Contact *-- PhoneNumber
```

| Класс | Назначение |
|---|---|
| `Contact`, `PhoneNumber` | Данные контакта и список телефонов с типами |
| `Validator` | Проверка полей, нормализация и календарная проверка даты |
| `PhoneBookService` | Добавление, изменение, удаление, поиск и сортировка |
| `IContactRepository` | Общий интерфейс загрузки и сохранения |
| `FileContactRepository` | Хранение контактов в текстовом файле |
| `PostgresContactRepository` | Хранение в PostgreSQL, SQL-параметры и транзакции |
| `AppConfig` | Чтение конфигурации и выбор хранилища |
| `MainWindow`, `ContactDialog` | Таблица контактов и форма редактирования |

Подробнее: [архитектура](https://github.com/wintafa/phonebook-oop/blob/task/2-qt-postgresql/docs/ARCHITECTURE.md), [консольное меню](https://github.com/wintafa/phonebook-oop/blob/task/2-qt-postgresql/docs/CONSOLE.md), [решения реализации](https://github.com/wintafa/phonebook-oop/blob/task/2-qt-postgresql/docs/DEFENSE.md).

После сборки тесты запускаются командой `ctest --test-dir build --output-on-failure`. Для теста PostgreSQL задаётся `PHONEBOOK_TEST_DSN`; без подключения этот тест пропускается. Программа рассчитана на один работающий экземпляр. Выбор другого хранилища не переносит в него контакты автоматически.
