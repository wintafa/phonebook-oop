# Сдача работы

В исходном задании требуется отдельный branch и незакрытый Pull Request для задач 0, 1 и 2. Проект опубликован в приватном репозитории [wintafa/phonebook-oop](https://github.com/wintafa/phonebook-oop). Ветки загружены, все три PR созданы и проверены открытыми 17.12.2026.

| Этап | Pull Request | База |
|---|---|---|
| Архитектура | [#1](https://github.com/wintafa/phonebook-oop/pull/1) | `main` |
| Консоль и файл без Qt | [#2](https://github.com/wintafa/phonebook-oop/pull/2) | `task/0-architecture` |
| Qt и PostgreSQL | [#3](https://github.com/wintafa/phonebook-oop/pull/3) | `task/1-console` |

Готовый код находится в ветке `task/2-qt-postgresql`. Этапы не слиты в `main`, поскольку по заданию сначала требуется принятие преподавателем.

Отчёт загружен вместе с проектом: [PDF](https://github.com/wintafa/phonebook-oop/blob/task/2-qt-postgresql/report/report.pdf), [DOCX](https://github.com/wintafa/phonebook-oop/blob/task/2-qt-postgresql/report/report.docx). Репозиторий приватный: для просмотра преподавателю потребуется доступ. Его аккаунт пока не указан, приглашение не отправлялось.

Для сдачи остаётся заполнить титульный лист и внести ссылку на отчёт в таблицу преподавателя. Ссылка на таблицу не предоставлена, запись в неё не выполнялась. При необходимости отчёт можно разместить в выбранном учебном облаке.

## Восстановление истории из архива

Рядом с архивом исходников передаётся `phonebook-history.bundle`. В нём сохранены четыре ветки и коммиты. Чтобы получить репозиторий с историей:

```sh
git clone phonebook-history.bundle phonebook
cd phonebook
git switch -c main origin/main
git switch -c task/0-architecture origin/task/0-architecture
git switch -c task/1-console origin/task/1-console
git switch task/2-qt-postgresql
```

При клонировании bundle Git сразу выбирает итоговую ветку `task/2-qt-postgresql`. Если локальная ветка уже существует, используйте `git switch имя-ветки` без `-c`. ZIP содержит файлы итогового этапа и сам bundle; для работы с ветками клонируйте bundle в новый каталог. Уже существующий локальный репозиторий в рабочей папке тоже содержит эти ветки.

## Резервная публикация в другом репозитории

Создайте пустой репозиторий без автоматически добавленных README и лицензии. Укажите его реальную ссылку вместо примера:

```sh
git remote rename origin bundle
git remote add origin https://github.com/YOUR-ACCOUNT/phonebook.git
git push -u origin main task/0-architecture task/1-console task/2-qt-postgresql
```

`git remote rename` нужен после клонирования bundle; в изначальном локальном репозитории `origin` ещё нет, и этот шаг пропускается.

Создайте PR с такими базами:

| Задача | Head | Base | Описание |
|---|---|---|---|
| 0 | `task/0-architecture` | `main` | `docs/pr-0.md` |
| 1 | `task/1-console` | `task/0-architecture` | `docs/pr-1.md` |
| 2 | `task/2-qt-postgresql` | `task/1-console` | `docs/pr-2.md` |

Такие базы позволяют проверить каждый этап отдельно. После принятия и слияния предыдущего этапа базу следующего PR можно переключить на `main`. Не закрывайте и не сливайте PR до принятия преподавателем.

С установленным и авторизованным GitHub CLI PR можно создать командами:

```sh
gh pr create --base main --head task/0-architecture --title "Задача 0: архитектура справочника" --body-file docs/pr-0.md
gh pr create --base task/0-architecture --head task/1-console --title "Задача 1: консоль и файл без Qt" --body-file docs/pr-1.md
gh pr create --base task/1-console --head task/2-qt-postgresql --title "Задача 2: интерфейс Qt и PostgreSQL" --body-file docs/pr-2.md
```

## Отчёт

Впишите ФИО, группу и преподавателя на титульном листе. DOCX и PDF уже хранятся в каталоге `report/` репозитория. При загрузке исправленного отчёта сохраните имена файлов, чтобы опубликованные ссылки продолжили работать. Проверьте доступ преподавателя и внесите ссылку в таблицу сдачи. Скриншоты в отчёте получены при фактическом запуске Qt-тестов на синтетических контактах.
