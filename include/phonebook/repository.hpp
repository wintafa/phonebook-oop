#pragma once
#include "contact.hpp"
#include <filesystem>

namespace phonebook {
class IContactRepository {
public:
    virtual ~IContactRepository() = default;
    virtual std::vector<Contact> load() = 0;
    virtual void save(const std::vector<Contact>& contacts) = 0;
};
class FileContactRepository final : public IContactRepository {
    std::filesystem::path path_;
public:
    explicit FileContactRepository(std::filesystem::path path) : path_(std::move(path)) {}
    std::vector<Contact> load() override;
    void save(const std::vector<Contact>& contacts) override;
};
}
