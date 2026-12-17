#pragma once
#include "contact.hpp"
#include <stdexcept>

namespace phonebook {
class ValidationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
class Validator {
public:
    static std::string trim(const std::string& text);
    static std::string folded(const std::string& text);
    static int compare(const std::string& left, const std::string& right);
    static std::string name(const std::string& value, bool required = true);
    static std::string email(const std::string& value);
    static std::string phone(const std::string& value);
    static std::string address(const std::string& value);
    static std::string date(const std::string& value, const std::string& today = todayIso());
    static std::string todayIso();
    static Contact contact(Contact value);
};
}
