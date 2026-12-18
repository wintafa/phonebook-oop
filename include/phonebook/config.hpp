#pragma once
#include <filesystem>
#include <string>

namespace phonebook {
struct AppConfig {
    std::string storage = "file";
    std::filesystem::path filePath = "contacts.pb";
    std::string postgresDsn;
    static AppConfig load(const std::filesystem::path& path);
};
}
