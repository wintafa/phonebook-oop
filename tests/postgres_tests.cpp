#include "phonebook/postgres_repository.hpp"
#include "phonebook/service.hpp"
#include "phonebook/validator.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

using namespace phonebook;
namespace {
void sql(PGconn* connection, const std::string& query) {
    PGresult* result = PQexec(connection, query.c_str());
    const bool ok = result && PQresultStatus(result) == PGRES_COMMAND_OK;
    const std::string error = ok ? "" : PQerrorMessage(connection);
    PQclear(result);
    if (!ok) throw std::runtime_error(error);
}
void check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
Contact contact() {
    Contact c; c.firstName = "Иван"; c.lastName = "Иванов"; c.patronymic = "Иванович";
    c.address = "ул. Мира, дом 1 'А'"; c.email = "ivan1@example.ru"; c.birthDate = "2000-02-29";
    c.phones = {{PhoneType::Home, "+78121234567"}, {PhoneType::Work, "+79001234567"}};
    return c;
}
}
int main() {
    const char* env = std::getenv("PHONEBOOK_TEST_DSN");
    if (!env || !*env) { std::cout << "SKIP: задайте PHONEBOOK_TEST_DSN для проверки реальной PostgreSQL\n"; return 77; }
    std::unique_ptr<PGconn, decltype(&PQfinish)> admin(PQconnectdb(env), &PQfinish);
    if (!admin || PQstatus(admin.get()) != CONNECTION_OK) { std::cerr << "Тестовая PostgreSQL недоступна\n"; return 1; }
    // Never use existing application tables: all test changes are confined to a new schema.
    const std::string schema = "phonebook_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    bool created = false;
    try {
        sql(admin.get(), "CREATE SCHEMA " + schema); created = true;
        const std::string dsn = std::string(env) + " options='-c search_path=" + schema + "'";
        {
            PhoneBookService service(std::make_unique<PostgresContactRepository>(dsn));
            const auto id = service.add(contact());
            check(service.all().size() == 1, "Добавление в БД");
            PhoneBookService restarted(std::make_unique<PostgresContactRepository>(dsn));
            check(restarted.all().size() == 1 && restarted.all()[0].phones.size() == 2, "Загрузка после перезапуска");
            check(restarted.all()[0].address == contact().address, "Кавычки и кириллица в SQL-параметрах");
            auto edited = contact(); edited.firstName = "Анна"; edited.birthDate = ""; edited.patronymic = "";
            edited.address = "улица О'Коннора, дом 7";
            edited.phones = {{PhoneType::Service, "+79991234567"}};
            restarted.update(id, edited);
            auto loaded = PostgresContactRepository(dsn).load();
            check(loaded.size() == 1 && loaded[0].firstName == "Анна" && loaded[0].phones.size() == 1, "Редактирование и телефоны");
            check(loaded[0].birthDate.empty() && loaded[0].address == edited.address, "NULL-дата и защита параметров");
            // Bypass domain validation deliberately: SQL constraint must roll back the preceding DELETE.
            PostgresContactRepository direct(dsn);
            auto injection = loaded;
            injection[0].address = "'); DROP TABLE phonebook_contacts; --";
            direct.save(injection);
            check(direct.load()[0].address == injection[0].address, "SQL-текст в параметре должен сохраниться как строка");
            direct.save(loaded);
            auto invalid = loaded; invalid[0].phones.push_back(invalid[0].phones[0]);
            bool failed = false;
            try { direct.save(invalid); } catch (const std::exception&) { failed = true; }
            check(failed, "Ожидается нарушение UNIQUE");
            loaded = direct.load();
            check(loaded.size() == 1 && loaded[0].phones.size() == 1 && loaded[0].firstName == "Анна", "Транзакция должна сохранить старые данные");
            restarted.remove(id);
            check(direct.load().empty(), "Удаление и ON DELETE CASCADE");
        }
        sql(admin.get(), "DROP SCHEMA " + schema + " CASCADE"); created = false;
        std::cout << "PASS: PostgreSQL CRUD, перезапуск, Unicode, SQL-параметры, откат транзакции, каскад\n";
        return 0;
    } catch (const std::exception& e) {
        if (created) { try { sql(admin.get(), "DROP SCHEMA " + schema + " CASCADE"); } catch (...) {} }
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
