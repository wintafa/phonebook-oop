#include "phonebook/repository.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace phonebook {
std::vector<Contact> FileContactRepository::load() {
    if (!std::filesystem::exists(path_)) return {};
    std::ifstream input(path_, std::ios::binary);
    if (!input) throw std::runtime_error("Не удалось открыть файл справочника");
    std::string line;
    if (!std::getline(input, line) || (line != "PHONEBOOK 1" && line != "PHONEBOOK 1\r"))
        throw std::runtime_error("Повреждён заголовок или неизвестная версия файла");
    std::vector<Contact> contacts;
    std::set<std::int64_t> ids;
    std::size_t lineNo = 1;
    while (std::getline(input, line)) {
        ++lineNo;
        if (line.empty() || line == "\r") continue;
        std::istringstream row(line);
        Contact c;
        std::int64_t count = 0;
        bool valid = static_cast<bool>(row >> c.id >> std::quoted(c.firstName) >> std::quoted(c.lastName)
            >> std::quoted(c.patronymic) >> std::quoted(c.address) >> std::quoted(c.birthDate)
            >> std::quoted(c.email) >> count);
        if (!valid || c.id <= 0 || count < 1 || static_cast<std::uint64_t>(count) > line.size() || !ids.insert(c.id).second)
            throw std::runtime_error("Повреждена запись файла, строка " + std::to_string(lineNo));
        for (std::int64_t i = 0; i < count; ++i) {
            int type = -1;
            PhoneNumber phone;
            if (!(row >> type >> std::quoted(phone.number)) || type < 0 || type > 2)
                throw std::runtime_error("Повреждён телефон в строке " + std::to_string(lineNo));
            phone.type = static_cast<PhoneType>(type);
            c.phones.push_back(std::move(phone));
        }
        row >> std::ws;
        if (!row.eof()) throw std::runtime_error("Лишние данные в строке " + std::to_string(lineNo));
        contacts.push_back(std::move(c));
    }
    if (input.bad()) throw std::runtime_error("Ошибка чтения файла справочника");
    return contacts;
}
void FileContactRepository::save(const std::vector<Contact>& contacts) {
    const auto parent = path_.parent_path();
    if (!parent.empty()) std::filesystem::create_directories(parent);
    auto temp = path_;
    temp += ".tmp." + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())
        + "." + std::to_string(std::random_device{}());
    try {
        std::ofstream output(temp, std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("Не удалось создать временный файл справочника");
        output << "PHONEBOOK 1\n";
        for (const auto& c : contacts) {
            output << c.id << ' ' << std::quoted(c.firstName) << ' ' << std::quoted(c.lastName) << ' '
                << std::quoted(c.patronymic) << ' ' << std::quoted(c.address) << ' '
                << std::quoted(c.birthDate) << ' ' << std::quoted(c.email) << ' ' << c.phones.size();
            for (const auto& phone : c.phones) output << ' ' << static_cast<int>(phone.type) << ' ' << std::quoted(phone.number);
            output << '\n';
        }
        output.flush();
        if (!output) throw std::runtime_error("Ошибка записи: исходный файл сохранён");
        output.close();
        if (!output) throw std::runtime_error("Ошибка закрытия файла: исходный файл сохранён");
#ifdef _WIN32
        if (!MoveFileExW(temp.c_str(), path_.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Не удалось заменить файл справочника");
#else
        if (std::rename(temp.c_str(), path_.c_str()) != 0)
            throw std::runtime_error("Не удалось заменить файл справочника");
#endif
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temp, ignored);
        throw;
    }
}
}
