#include "phonebook/config.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace phonebook;
int main() {
    const auto temp = std::filesystem::temp_directory_path() / ("phonebook-config-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        std::filesystem::create_directories(temp);
        const auto path = temp / "test.conf";
        std::ofstream(path) << "\xEF\xBB\xBF# test\n storage = file\nfile_path=../contacts.pb\n";
        auto config = AppConfig::load(path);
        if (config.storage != "file" || config.filePath.lexically_normal() != (temp / "../contacts.pb").lexically_normal())
            throw std::runtime_error("Относительный путь или BOM разобран неверно");
        int rejected = 0;
        for (const auto& text : {"storage=unknown", "storage=file\nstorage=file", "unknown=1", "storage", "file_path="}) {
            std::ofstream(path) << text;
            try { AppConfig::load(path); } catch (const std::exception&) { ++rejected; }
        }
        if (rejected != 5) throw std::runtime_error("Некорректная конфигурация должна отвергаться");
        std::ofstream(path) << "storage=postgres\npostgres_dsn=host=localhost dbname=test connect_timeout=5\n";
        if (AppConfig::load(path).storage != "postgres") throw std::runtime_error("PostgreSQL не выбран");
        std::filesystem::remove_all(temp);
        std::cout << "PASS: конфигурация, BOM, пути и 5 некорректных вариантов\n";
        return 0;
    } catch (const std::exception& e) {
        std::filesystem::remove_all(temp);
        std::cerr << e.what() << '\n';
        return 1;
    }
}
