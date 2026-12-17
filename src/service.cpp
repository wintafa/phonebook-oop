#include "phonebook/service.hpp"
#include "phonebook/validator.hpp"
#include <algorithm>
#include <limits>
#include <set>

namespace phonebook {
PhoneBookService::PhoneBookService(std::unique_ptr<IContactRepository> repository) : repository_(std::move(repository)) {
    if (!repository_) throw std::invalid_argument("Хранилище не задано");
    auto loaded = repository_->load();
    std::set<std::int64_t> ids;
    for (auto& c : loaded) {
        if (c.id <= 0 || !ids.insert(c.id).second) throw std::runtime_error("Некорректный или повторяющийся ID контакта");
        c = Validator::contact(std::move(c));
    }
    contacts_ = std::move(loaded);
}
std::int64_t PhoneBookService::add(Contact contact) {
    contact = Validator::contact(std::move(contact));
    std::int64_t lastId = 0;
    for (const auto& c : contacts_) lastId = std::max(lastId, c.id);
    if (lastId == std::numeric_limits<std::int64_t>::max()) throw std::runtime_error("Закончились ID контактов");
    contact.id = lastId + 1;
    auto next = contacts_;
    next.push_back(contact);
    repository_->save(next);
    contacts_ = std::move(next);
    return contact.id;
}
void PhoneBookService::update(std::int64_t id, Contact contact) {
    auto next = contacts_;
    const auto found = std::find_if(next.begin(), next.end(), [id](const Contact& c) { return c.id == id; });
    if (found == next.end()) throw std::runtime_error("Контакт не найден");
    contact = Validator::contact(std::move(contact));
    contact.id = id;
    *found = std::move(contact);
    repository_->save(next);
    contacts_ = std::move(next);
}
void PhoneBookService::remove(std::int64_t id) {
    auto next = contacts_;
    const auto found = std::find_if(next.begin(), next.end(), [id](const Contact& c) { return c.id == id; });
    if (found == next.end()) throw std::runtime_error("Контакт не найден");
    next.erase(found);
    repository_->save(next);
    contacts_ = std::move(next);
}
std::vector<Contact> PhoneBookService::query(const SearchFilter& filter, Field sortBy, bool ascending) const {
    const auto contains = [](const std::string& value, const std::string& needle) {
        return Validator::folded(value).find(Validator::folded(needle)) != std::string::npos;
    };
    std::string phoneNeedle;
    const auto rawPhone = Validator::trim(filter.phone);
    for (char c : rawPhone) if (c >= '0' && c <= '9') phoneNeedle += c;
    // Full Russian numbers entered as 8... and +7... have the same canonical prefix.
    if (phoneNeedle.size() == 11 && phoneNeedle.front() == '8') phoneNeedle.front() = '7';
    std::vector<Contact> result;
    for (const auto& c : contacts_) {
        bool phoneMatch = rawPhone.empty();
        if (!phoneMatch && !phoneNeedle.empty()) {
            phoneMatch = std::any_of(c.phones.begin(), c.phones.end(), [&](const PhoneNumber& p) {
                return p.number.find(phoneNeedle) != std::string::npos;
            });
        }
        if (contains(c.firstName, filter.firstName) && contains(c.lastName, filter.lastName)
            && contains(c.patronymic, filter.patronymic) && contains(c.address, filter.address)
            && contains(c.email, filter.email) && contains(displayDate(c.birthDate), filter.birthDate) && phoneMatch)
            result.push_back(c);
    }
    std::stable_sort(result.begin(), result.end(), [&](const Contact& a, const Contact& b) {
        const auto left = fieldValue(a, sortBy), right = fieldValue(b, sortBy);
        const int cmp = sortBy == Field::BirthDate ? left.compare(right) : Validator::compare(left, right);
        if (cmp == 0) return a.id < b.id;
        return ascending ? cmp < 0 : cmp > 0;
    });
    return result;
}
}
