#include "phonebook/postgres_repository.hpp"
#include <stdexcept>
#include <string>

namespace phonebook {
namespace {
struct ResultDeleter { void operator()(PGresult* result) const { PQclear(result); } };
using Result = std::unique_ptr<PGresult, ResultDeleter>;
Result execute(PGconn* connection, const char* sql, const std::vector<std::string>& values = {}) {
    std::vector<const char*> parameters;
    for (const auto& value : values) parameters.push_back(value.c_str());
    Result result(values.empty() ? PQexec(connection, sql) : PQexecParams(connection, sql,
        static_cast<int>(parameters.size()), nullptr, parameters.data(), nullptr, nullptr, 0));
    if (!result || (PQresultStatus(result.get()) != PGRES_COMMAND_OK && PQresultStatus(result.get()) != PGRES_TUPLES_OK))
        throw std::runtime_error(std::string("PostgreSQL: ") + (result ? PQresultErrorMessage(result.get()) : PQerrorMessage(connection)));
    return result;
}
}
PostgresContactRepository::PostgresContactRepository(const std::string& dsn) : connection_(PQconnectdb(dsn.c_str())) {
    if (!connection_ || PQstatus(connection_.get()) != CONNECTION_OK)
        throw std::runtime_error("Не удалось подключиться к PostgreSQL. Проверьте адрес, базу, пользователя и пароль.");
    if (PQsetClientEncoding(connection_.get(), "UTF8") != 0) throw std::runtime_error("PostgreSQL: не удалось включить UTF-8");
    // The supplied DSN can override connect_timeout; this is set on established SQL sessions.
    execute(connection_.get(), "SET statement_timeout = '10s'");
    execute(connection_.get(), "SET lock_timeout = '5s'");
    execute(connection_.get(), "BEGIN");
    try {
        execute(connection_.get(), R"SQL(
            CREATE TABLE IF NOT EXISTS phonebook_contacts (
                id BIGINT PRIMARY KEY CHECK (id > 0),
                first_name TEXT NOT NULL CHECK (first_name <> ''),
                last_name TEXT NOT NULL CHECK (last_name <> ''),
                patronymic TEXT NOT NULL DEFAULT '', address TEXT NOT NULL DEFAULT '',
                birth_date DATE, email TEXT NOT NULL CHECK (email <> '')
            );
            CREATE TABLE IF NOT EXISTS phonebook_phones (
                contact_id BIGINT NOT NULL REFERENCES phonebook_contacts(id) ON DELETE CASCADE,
                ordinal INTEGER NOT NULL CHECK (ordinal >= 0),
                type SMALLINT NOT NULL CHECK (type BETWEEN 0 AND 2),
                number TEXT NOT NULL CHECK (number ~ '^\+7[0-9]{10}$'),
                PRIMARY KEY (contact_id, ordinal), UNIQUE (contact_id, number)
            );
        )SQL");
        execute(connection_.get(), "COMMIT");
    } catch (...) {
        Result ignored(PQexec(connection_.get(), "ROLLBACK"));
        throw;
    }
}
std::vector<Contact> PostgresContactRepository::load() {
    auto result = execute(connection_.get(), R"SQL(
        SELECT c.id, c.first_name, c.last_name, c.patronymic, c.address,
               COALESCE(to_char(c.birth_date, 'YYYY-MM-DD'), ''), c.email, p.type, p.number
        FROM phonebook_contacts c LEFT JOIN phonebook_phones p ON c.id = p.contact_id
        ORDER BY c.id, p.ordinal
    )SQL");
    std::vector<Contact> contacts;
    for (int row = 0; row < PQntuples(result.get()); ++row) {
        const auto value = [&](int column) { return std::string(PQgetvalue(result.get(), row, column)); };
        const auto id = std::stoll(value(0));
        if (contacts.empty() || contacts.back().id != id) {
            Contact c;
            c.id = id; c.firstName = value(1); c.lastName = value(2); c.patronymic = value(3);
            c.address = value(4); c.birthDate = value(5); c.email = value(6);
            contacts.push_back(std::move(c));
        }
        if (!PQgetisnull(result.get(), row, 7))
            contacts.back().phones.push_back({static_cast<PhoneType>(std::stoi(value(7))), value(8)});
    }
    return contacts;
}
void PostgresContactRepository::save(const std::vector<Contact>& contacts) {
    execute(connection_.get(), "BEGIN");
    try {
        execute(connection_.get(), "LOCK TABLE phonebook_contacts, phonebook_phones IN EXCLUSIVE MODE");
        execute(connection_.get(), "DELETE FROM phonebook_contacts");
        for (const auto& c : contacts) {
            execute(connection_.get(), R"SQL(
                INSERT INTO phonebook_contacts(id, first_name, last_name, patronymic, address, birth_date, email)
                VALUES ($1::bigint, $2, $3, $4, $5, NULLIF($6, '')::date, $7)
            )SQL", {std::to_string(c.id), c.firstName, c.lastName, c.patronymic, c.address, c.birthDate, c.email});
            for (std::size_t i = 0; i < c.phones.size(); ++i)
                execute(connection_.get(), "INSERT INTO phonebook_phones(contact_id, ordinal, type, number) VALUES ($1::bigint, $2::integer, $3::smallint, $4)",
                    {std::to_string(c.id), std::to_string(i), std::to_string(static_cast<int>(c.phones[i].type)), c.phones[i].number});
        }
        execute(connection_.get(), "COMMIT");
    } catch (...) {
        Result ignored(PQexec(connection_.get(), "ROLLBACK"));
        throw;
    }
}
}
