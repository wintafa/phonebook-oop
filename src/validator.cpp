#include "phonebook/validator.hpp"
#include <unicode/coll.h>
#include <unicode/normalizer2.h>
#include <unicode/regex.h>
#include <unicode/uchar.h>
#include <unicode/utf8.h>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <memory>
#include <set>
#include <sstream>

namespace phonebook {
namespace {
icu::UnicodeString unicode(const std::string& text) {
    // fromUTF8 заменяет ошибочные байты, поэтому UTF-8 проверяется до преобразования.
    int32_t pos = 0;
    if (text.size() > static_cast<std::size_t>(INT32_MAX)) throw ValidationError("Слишком длинная строка");
    const auto size = static_cast<int32_t>(text.size());
    while (pos < size) {
        UChar32 ch;
        U8_NEXT(text.data(), pos, size, ch);
        if (ch < 0) throw ValidationError("Недопустимая последовательность UTF-8");
    }
    return icu::UnicodeString::fromUTF8(text);
}
std::string utf8(const icu::UnicodeString& text) {
    std::string result;
    text.toUTF8String(result);
    return result;
}
bool matches(const std::string& text, const char* pattern) {
    UErrorCode status = U_ZERO_ERROR;
    const auto input = unicode(text);
    icu::RegexMatcher matcher(icu::UnicodeString::fromUTF8(pattern), input, 0, status);
    const bool result = matcher.matches(status);
    if (U_FAILURE(status)) throw std::runtime_error("Ошибка ICU при проверке регулярного выражения");
    return result;
}
}
std::string Validator::trim(const std::string& text) {
    auto value = unicode(text);
    int32_t first = 0, last = value.length();
    while (first < last && u_isUWhiteSpace(value.char32At(first))) first += U16_LENGTH(value.char32At(first));
    while (last > first) {
        const auto previous = value.moveIndex32(last, -1);
        if (!u_isUWhiteSpace(value.char32At(previous))) break;
        last = previous;
    }
    return utf8(value.tempSubStringBetween(first, last));
}
std::string Validator::folded(const std::string& text) { return utf8(unicode(trim(text)).foldCase()); }
int Validator::compare(const std::string& left, const std::string& right) {
    UErrorCode status = U_ZERO_ERROR;
    std::unique_ptr<icu::Collator> collator(icu::Collator::createInstance(icu::Locale("ru_RU"), status));
    if (U_FAILURE(status) || !collator) throw std::runtime_error("Не удалось создать Unicode-сортировку");
    collator->setStrength(icu::Collator::SECONDARY);
    const auto result = collator->compare(unicode(left), unicode(right), status);
    if (U_FAILURE(status)) throw std::runtime_error("Ошибка Unicode-сортировки");
    return static_cast<int>(result);
}
std::string Validator::name(const std::string& value, bool required) {
    const auto trimmed = trim(value);
    if (!required && trimmed.empty()) return {};
    UErrorCode status = U_ZERO_ERROR;
    const auto* normalizer = icu::Normalizer2::getNFCInstance(status);
    icu::UnicodeString normalized;
    if (U_FAILURE(status) || !normalizer) throw std::runtime_error("Ошибка Unicode-нормализации");
    normalizer->normalize(unicode(trimmed), normalized, status);
    if (U_FAILURE(status)) throw std::runtime_error("Ошибка Unicode-нормализации");
    const auto result = utf8(normalized);
    if (!matches(result, R"(\p{L}(?:[\p{L}0-9 -]*[\p{L}0-9])?)"))
        throw ValidationError("ФИО: начните с буквы; допустимы буквы, цифры, пробелы и дефис; дефис в конце запрещён");
    return result;
}
std::string Validator::email(const std::string& value) {
    const auto text = trim(value);
    const auto at = text.find('@');
    if (at == std::string::npos || text.find('@', at + 1) != std::string::npos)
        throw ValidationError("Email должен содержать один символ @");
    auto result = trim(text.substr(0, at)) + "@" + trim(text.substr(at + 1));
    if (!matches(result, R"([A-Za-z0-9]+@[A-Za-z0-9]+(?:\.[A-Za-z0-9]+)*)"))
        throw ValidationError("Email: имя и компоненты домена должны состоять из латинских букв и цифр");
    return result;
}
std::string Validator::phone(const std::string& value) {
    const auto text = trim(value);
    if (!matches(text, R"((?:\+7|8)(?:[0-9]{10}|\([0-9]{3}\)(?:[0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))"))
        throw ValidationError("Телефон: используйте +78121234567, 88121234567, +7(812)1234567, 8(812)1234567, +7(812)123-45-67 или 8(812)123-45-67");
    std::string digits;
    for (const char c : text) if (c >= '0' && c <= '9') digits += c;
    return "+7" + digits.substr(1);
}
std::string Validator::address(const std::string& value) {
    auto result = trim(value);
    if (!matches(result, R"([\p{L}\p{M}\p{N} .,\-/#№():'"\\]*)"))
        throw ValidationError("Адрес: используйте буквы, цифры, пробелы и адресную пунктуацию; переводы строк запрещены");
    return result;
}
std::string Validator::todayIso() {
    const auto now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    std::ostringstream result;
    result << std::put_time(&local, "%Y-%m-%d");
    return result.str();
}
std::string Validator::date(const std::string& value, const std::string& today) {
    const auto text = trim(value);
    if (text.empty()) return {};
    std::string iso;
    if (matches(text, R"([0-9]{2}\.[0-9]{2}\.[0-9]{4})"))
        iso = text.substr(6, 4) + "-" + text.substr(3, 2) + "-" + text.substr(0, 2);
    else if (matches(text, R"([0-9]{4}-[0-9]{2}-[0-9]{2})")) iso = text;
    else throw ValidationError("Дата: введите ДД.ММ.ГГГГ");
    const int year = std::stoi(iso.substr(0, 4)), month = std::stoi(iso.substr(5, 2)), day = std::stoi(iso.substr(8, 2));
    const bool leap = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    const int days[] = {31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > days[month - 1])
        throw ValidationError("Такой даты не существует в календаре");
    if (iso >= today) throw ValidationError("Дата рождения должна быть раньше сегодняшнего дня");
    return iso;
}
Contact Validator::contact(Contact value) {
    value.firstName = name(value.firstName);
    value.lastName = name(value.lastName);
    value.patronymic = name(value.patronymic, false);
    value.address = address(value.address);
    value.email = email(value.email);
    value.birthDate = date(value.birthDate);
    if (value.phones.empty()) throw ValidationError("Добавьте хотя бы один телефон");
    std::set<std::string> unique;
    for (auto& number : value.phones) {
        if (number.type != PhoneType::Work && number.type != PhoneType::Home && number.type != PhoneType::Service)
            throw ValidationError("Неизвестный тип телефона");
        number.number = phone(number.number);
        if (!unique.insert(number.number).second) throw ValidationError("Один номер не должен повторяться внутри контакта");
    }
    return value;
}
std::string displayDate(const std::string& iso) {
    return iso.empty() ? "" : iso.substr(8, 2) + "." + iso.substr(5, 2) + "." + iso.substr(0, 4);
}
std::string displayPhones(const Contact& contact) {
    std::string result;
    for (const auto& phone : contact.phones) {
        if (!result.empty()) result += "; ";
        result += std::string(phoneTypeName(phone.type)) + ": " + phone.number;
    }
    return result;
}
std::string fieldValue(const Contact& contact, Field field) {
    switch (field) {
    case Field::LastName: return contact.lastName;
    case Field::FirstName: return contact.firstName;
    case Field::Patronymic: return contact.patronymic;
    case Field::Address: return contact.address;
    case Field::BirthDate: return contact.birthDate;
    case Field::Email: return contact.email;
    case Field::Phones: return displayPhones(contact);
    }
    return {};
}
}
