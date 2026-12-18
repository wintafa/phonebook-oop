#pragma once
#include "repository.hpp"
#include <libpq-fe.h>
#include <memory>

namespace phonebook {
class PostgresContactRepository final : public IContactRepository {
    struct ConnectionDeleter { void operator()(PGconn* connection) const { PQfinish(connection); } };
    std::unique_ptr<PGconn, ConnectionDeleter> connection_;
public:
    explicit PostgresContactRepository(const std::string& dsn);
    std::vector<Contact> load() override;
    void save(const std::vector<Contact>& contacts) override;
};
}
