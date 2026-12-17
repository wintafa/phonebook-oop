#include "phonebook/service.hpp"
#include "phonebook/validator.hpp"
#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace phonebook;
namespace {
class EndOfInput : public std::exception {};
std::string ask(const std::string& label) {
    std::cout << label << ": ";
    std::string value;
    if (!std::getline(std::cin, value)) throw EndOfInput{};
    return value;
}
int integer(const std::string& label, int low, int high) {
    const auto text = Validator::trim(ask(label));
    std::size_t pos;
    const int value = std::stoi(text, &pos);
    if (pos != text.size() || value < low || value > high) throw std::runtime_error("Число вне допустимого диапазона");
    return value;
}
std::int64_t idInput() {
    const auto text = Validator::trim(ask("ID контакта"));
    std::size_t pos;
    const auto value = std::stoll(text, &pos);
    if (pos != text.size() || value < 1) throw std::runtime_error("Некорректный ID");
    return value;
}
Contact inputContact() {
    Contact c;
    c.firstName = ask("Имя *"); c.lastName = ask("Фамилия *"); c.patronymic = ask("Отчество");
    c.address = ask("Адрес"); c.birthDate = ask("Дата рождения ДД.ММ.ГГГГ (можно пусто)"); c.email = ask("Email *");
    std::cout << "Телефоны: после первого номера можно завершить ввод пустой строкой типа.\n";
    while (true) {
        const auto typeText = Validator::trim(ask("Тип: 1 — рабочий, 2 — домашний, 3 — служебный; пусто — готово"));
        if (typeText.empty()) break;
        if (typeText != "1" && typeText != "2" && typeText != "3") throw std::runtime_error("Неизвестный тип телефона");
        c.phones.push_back({static_cast<PhoneType>(std::stoi(typeText) - 1), ask("Телефон *")});
    }
    return c;
}
void print(const std::vector<Contact>& contacts) {
    std::cout << "Найдено: " << contacts.size() << '\n';
    for (const auto& c : contacts)
        std::cout << "[" << c.id << "] " << c.lastName << " " << c.firstName << " " << c.patronymic
            << "\n  Адрес: " << c.address << "\n  Дата: " << displayDate(c.birthDate)
            << "\n  Email: " << c.email << "\n  " << displayPhones(c) << '\n';
}
}
int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8); SetConsoleOutputCP(CP_UTF8);
#endif
    if (argc > 2 || (argc == 2 && std::string(argv[1]) == "--help")) {
        std::cout << "phonebook_cli [путь-к-файлу.pb]\n";
        return argc > 2 ? 1 : 0;
    }
    try {
        PhoneBookService book(std::make_unique<FileContactRepository>(argc == 2 ? std::filesystem::u8path(argv[1]) : "data/contacts.pb"));
        Field sortBy = Field::LastName;
        bool ascending = true;
        while (true) {
            try {
                std::cout << "\n1 — список; 2 — добавить; 3 — изменить; 4 — удалить; 5 — поиск; 6 — сортировка; 0 — выход\n";
                const int command = integer("Команда", 0, 6);
                if (command == 0) break;
                if (command == 1) print(book.query({}, sortBy, ascending));
                else if (command == 2) {
                    const auto id = book.add(inputContact());
                    std::cout << "Сохранён контакт ID " << id << '\n';
                } else if (command == 3) {
                    const auto id = idInput();
                    const auto& all = book.all();
                    const auto found = std::find_if(all.begin(), all.end(), [id](const Contact& c) { return c.id == id; });
                    if (found == all.end()) throw std::runtime_error("Контакт не найден");
                    print({*found});
                    std::cout << "Введите все новые поля (пусто очищает необязательные поля).\n";
                    book.update(id, inputContact());
                    std::cout << "Изменения сохранены\n";
                } else if (command == 4) {
                    const auto id = idInput();
                    if (ask("Удалить контакт? Введите да") == "да") { book.remove(id); std::cout << "Контакт удалён\n"; }
                } else if (command == 5) {
                    SearchFilter f;
                    std::cout << "Пустое поле не ограничивает поиск; условия объединяются через И.\n";
                    f.lastName = ask("Фамилия"); f.firstName = ask("Имя"); f.patronymic = ask("Отчество");
                    f.address = ask("Адрес"); f.birthDate = ask("Дата рождения (часть ДД.ММ.ГГГГ)");
                    f.email = ask("Email"); f.phone = ask("Телефон");
                    print(book.query(f, sortBy, ascending));
                } else if (command == 6) {
                    sortBy = static_cast<Field>(integer("1 — фамилия, 2 — имя, 3 — отчество, 4 — адрес, 5 — дата, 6 — email, 7 — телефоны", 1, 7) - 1);
                    ascending = integer("1 — по возрастанию, 2 — по убыванию", 1, 2) == 1;
                    print(book.query({}, sortBy, ascending));
                }
            } catch (const EndOfInput&) { break; }
              catch (const std::exception& e) { std::cerr << "Ошибка: " << e.what() << '\n'; }
        }
    } catch (const std::exception& e) {
        std::cerr << "Не удалось открыть справочник: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
