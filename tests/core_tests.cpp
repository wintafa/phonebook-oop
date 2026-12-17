#include "phonebook/service.hpp"
#include "phonebook/validator.hpp"
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace phonebook;
namespace {
int checks = 0;
void check(bool value, const char* message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
void rejects(const std::function<void()>& operation) {
    bool thrown = false;
    try { operation(); } catch (const std::exception&) { thrown = true; }
    check(thrown, "Ожидался отказ для некорректных данных");
}
Contact sample(std::string first = "Иван", std::string last = "Иванов") {
    Contact c;
    c.firstName = std::move(first); c.lastName = std::move(last);
    c.patronymic = "Иванович"; c.email = "ivan1@example.ru";
    c.address = "Санкт-Петербург, ул. Мира, д. 1/2"; c.birthDate = "29.02.2000";
    c.phones = {{PhoneType::Home, "8(812)123-45-67"}, {PhoneType::Work, "+79001234567"}};
    return c;
}
struct MemoryRepository : IContactRepository {
    std::vector<Contact> data;
    bool fail = false;
    std::vector<Contact> load() override { return data; }
    void save(const std::vector<Contact>& contacts) override {
        if (fail) throw std::runtime_error("Имитируем отказ диска");
        data = contacts;
    }
};
}
int main() {
    const auto temp = std::filesystem::temp_directory_path() / ("phonebook-tests-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        std::filesystem::create_directories(temp);
        for (const auto& text : {"Иван", "Ёлкин", "Анна-Мария", "Иван 2", "A", "Ли", "Émile", "张三"})
            check(!Validator::name(text).empty(), "Допустимое ФИО отвергнуто");
        check(Validator::name("  Иван  ") == "Иван", "Trim ФИО");
        check(Validator::name("\xC2\xA0Иван\xC2\xA0") == "Иван", "Unicode trim");
        check(Validator::name("", false).empty(), "Необязательное отчество");
        for (const auto& text : {"", "-Иван", "Иван-", "1Иван", "Иван_", "Иван!", "Иван\nПетр"})
            rejects([&] { Validator::name(text); });
        rejects([] { Validator::name(std::string("\xFF", 1)); });
        for (const auto& number : {"+78121234567", "88121234567", "+7(812)1234567", "8(812)1234567", "+7(812)123-45-67", "8(812)123-45-67"})
            check(Validator::phone(number) == "+78121234567", "Нормализация телефона");
        for (const auto& number : {"78121234567", "+7(8121234567", "+7(812)123-4567", "8812123456", "+7812 1234567", "+7(812)1234567x"})
            rejects([&] { Validator::phone(number); });
        check(Validator::email("  Ivan1  @  example.ru  ") == "Ivan1@example.ru", "Пробелы email");
        check(Validator::email("a@b") == "a@b", "Домен без зоны разрешён заданием");
        for (const auto& email : {"", "a@@b.ru", "и@b.ru", "a_b@b.ru", "a b@b.ru", "a@b..ru", "a@.ru", "a@b ru", "a@b-ru"})
            rejects([&] { Validator::email(email); });
        check(Validator::date("29.02.2000", "2026-12-17") == "2000-02-29", "Високосный 2000");
        check(Validator::date("29.02.2024", "2026-12-17") == "2024-02-29", "Високосный 2024");
        check(Validator::date("16.12.2026", "2026-12-17") == "2026-12-16", "Вчера допустимо");
        check(Validator::date("", "2026-12-17").empty(), "Пустая дата");
        for (const auto& date : {"29.02.1900", "29.02.2023", "31.04.2000", "00.01.2000", "01.00.2000", "01.13.2000", "01.01.0000", "17.12.2026", "18.12.2026", "1.1.2000"})
            rejects([&] { Validator::date(date, "2026-12-17"); });
        rejects([] { Validator::address("Адрес\nвторая строка"); });
        rejects([] { auto c = sample(); c.phones.clear(); Validator::contact(c); });
        rejects([] { auto c = sample(); c.phones.push_back({PhoneType::Service, "+78121234567"}); Validator::contact(c); });
        rejects([] { auto c = sample(); c.phones[0].type = static_cast<PhoneType>(-1); Validator::contact(c); });
        std::cout << "OK: Unicode, ФИО, email, 6 форматов телефона, календарь\n";

        auto repository = std::make_unique<MemoryRepository>();
        auto* raw = repository.get();
        PhoneBookService service(std::move(repository));
        const auto firstId = service.add(sample());
        auto second = sample("Анна", "Яковлева"); second.birthDate = "01.01.1990";
        const auto secondId = service.add(second);
        check(firstId != secondId && service.all().size() == 2, "Добавление и ID");
        SearchFilter filter; filter.lastName = "ИВАН"; filter.email = "EXAMPLE";
        check(service.query(filter).size() == 1, "И-поиск и Unicode-регистр");
        filter.firstName = "Анна";
        check(service.query(filter).empty(), "Условия поиска должны объединяться через И");
        filter = {}; filter.phone = "88121234567";
        check(service.query(filter).size() == 2, "Поиск полного телефона с 8");
        filter.phone = "123-45";
        check(service.query(filter).size() == 2, "Поиск части телефона");
        filter.phone = "abc";
        check(service.query(filter).empty(), "Некорректный запрос телефона не должен совпадать со всем");
        check(service.query({}, Field::BirthDate).front().id == secondId, "Календарная сортировка");
        check(service.query({}, Field::LastName, false).front().id == secondId, "Обратная сортировка ФИО");
        auto edited = sample("Пётр", "Петров"); edited.patronymic = ""; edited.address = ""; edited.birthDate = "";
        service.update(firstId, edited);
        check(service.all().front().firstName == "Пётр" && service.all().front().birthDate.empty(), "Изменение и очистка полей");
        raw->fail = true;
        rejects([&] { service.add(sample()); });
        rejects([&] { service.update(firstId, sample("Олег")); });
        rejects([&] { service.remove(firstId); });
        check(service.all().size() == 2 && service.all().front().firstName == "Пётр", "Откат состояния при ошибке сохранения");
        raw->fail = false;
        service.remove(secondId);
        check(service.all().size() == 1, "Удаление");
        rejects([&] { service.update(9999, sample()); });
        rejects([&] { service.remove(9999); });
        std::cout << "OK: CRUD, поиск, сортировка, откат при отказе хранилища\n";

        const auto path = temp / "contacts.pb";
        {
            PhoneBookService fileService(std::make_unique<FileContactRepository>(path));
            check(fileService.all().empty(), "Отсутствующий файл = пустой справочник");
            auto c = sample(); c.address = "ул. Мира, дом 1, квартира \"А\"";
            fileService.add(c);
            fileService.add(sample("Анна", "Смирнова")); // Second save replaces existing file.
        }
        {
            PhoneBookService fileService(std::make_unique<FileContactRepository>(path));
            check(fileService.all().size() == 2, "Файл переживает перезапуск");
            check(fileService.all()[0].address.find("\"А\"") != std::string::npos, "Экранирование кавычек");
            check(fileService.all()[0].phones.size() == 2, "Несколько телефонов в файле");
            fileService.remove(fileService.all().front().id);
            fileService.remove(fileService.all().front().id);
        }
        check(FileContactRepository(path).load().empty(), "Удаление последнего контакта сохраняется");
        for (const auto& corrupt : {"", "PHONEBOOK 9\n", "PHONEBOOK 1\nwrong\n", "PHONEBOOK 1\n1 \"A\" \"B\" \"\" \"\" \"\" \"a@b\" 1 9 \"+78121234567\"\n"}) {
            std::ofstream(path) << corrupt;
            rejects([&] { FileContactRepository(path).load(); });
        }
        // A directory cannot be replaced by a file; verify original remains and temp is removed.
        const auto occupied = temp / "occupied";
        std::filesystem::create_directory(occupied);
        rejects([&] { FileContactRepository(occupied).save({Validator::contact(sample())}); });
        check(std::filesystem::is_directory(occupied), "Исходный объект должен сохраниться при отказе");
        for (const auto& entry : std::filesystem::directory_iterator(temp))
            check(entry.path().filename().string().find(".tmp.") == std::string::npos, "Временный файл должен удаляться");
        std::cout << "OK: файл, повторное сохранение, повреждения, ошибка замены\n";
        std::filesystem::remove_all(temp);
        std::cout << "PASS: " << checks << " проверок\n";
        return 0;
    } catch (const std::exception& e) {
        std::filesystem::remove_all(temp);
        std::cerr << "FAIL after " << checks << ": " << e.what() << '\n';
        return 1;
    }
}
