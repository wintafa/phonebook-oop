#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace phonebook {
enum class PhoneType { Work, Home, Service };
struct PhoneNumber {
    PhoneType type = PhoneType::Home;
    std::string number;
};
struct Contact {
    std::int64_t id = 0;
    std::string firstName, lastName, patronymic, address;
    std::string birthDate; // ГГГГ-ММ-ДД; пустая строка означает, что дата не указана.
    std::string email;
    std::vector<PhoneNumber> phones;
};
enum class Field { LastName, FirstName, Patronymic, Address, BirthDate, Email, Phones };
struct SearchFilter {
    std::string lastName, firstName, patronymic, address, birthDate, email, phone;
};
inline const char* phoneTypeName(PhoneType type) {
    switch (type) {
    case PhoneType::Work: return "Рабочий";
    case PhoneType::Home: return "Домашний";
    case PhoneType::Service: return "Служебный";
    }
    return "Неизвестный";
}
std::string displayDate(const std::string& iso);
std::string displayPhones(const Contact& contact);
std::string fieldValue(const Contact& contact, Field field);
}
