#pragma once
#include "repository.hpp"
#include <memory>

namespace phonebook {
class PhoneBookService {
    std::unique_ptr<IContactRepository> repository_;
    std::vector<Contact> contacts_;
public:
    explicit PhoneBookService(std::unique_ptr<IContactRepository> repository);
    const std::vector<Contact>& all() const { return contacts_; }
    std::int64_t add(Contact contact);
    void update(std::int64_t id, Contact contact);
    void remove(std::int64_t id);
    std::vector<Contact> query(const SearchFilter& filter = {}, Field sortBy = Field::LastName,
                               bool ascending = true) const;
};
}
