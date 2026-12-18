#include "phonebook/config.hpp"
#include "phonebook/validator.hpp"
#include <cstdlib>
#include <fstream>
#include <set>
#include <stdexcept>

namespace phonebook {
AppConfig AppConfig::load(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Не удалось открыть конфигурацию: " + path.u8string());
    AppConfig config;
    std::set<std::string> seen;
    std::string line;
    bool first = true;
    while (std::getline(input, line)) {
        if (first && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        first = false;
        line = Validator::trim(line);
        if (line.empty() || line[0] == '#') continue;
        const auto equal = line.find('=');
        if (equal == std::string::npos) throw std::runtime_error("Строка конфигурации должна иметь вид ключ=значение");
        const auto key = Validator::trim(line.substr(0, equal)), value = Validator::trim(line.substr(equal + 1));
        if (!seen.insert(key).second) throw std::runtime_error("Повтор ключа конфигурации: " + key);
        if (key == "storage") config.storage = value;
        else if (key == "file_path") config.filePath = std::filesystem::u8path(value);
        else if (key == "postgres_dsn") config.postgresDsn = value;
        else throw std::runtime_error("Неизвестный ключ конфигурации: " + key);
    }
    if (input.bad()) throw std::runtime_error("Ошибка чтения конфигурации");
    if (config.storage != "file" && config.storage != "postgres") throw std::runtime_error("storage должен быть file или postgres");
    if (config.filePath.empty()) throw std::runtime_error("file_path не должен быть пустым");
    if (config.filePath.is_relative()) config.filePath = path.parent_path() / config.filePath;
    if (const char* dsn = std::getenv("PHONEBOOK_PG_DSN")) if (*dsn) config.postgresDsn = dsn;
    if (config.storage == "postgres" && config.postgresDsn.empty())
        throw std::runtime_error("Укажите postgres_dsn или переменную PHONEBOOK_PG_DSN");
    return config;
}
}
