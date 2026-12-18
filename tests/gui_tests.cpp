#include "main_window.hpp"
#include "contact_dialog.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDir>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <exception>
#include <functional>
#include <iostream>

using namespace phonebook;
namespace {
int checks = 0;
void check(bool value, const char* message) { ++checks; if (!value) throw std::runtime_error(message); }
template<class T> T* child(QWidget* widget, const char* name) {
    auto* result = widget->findChild<T*>(name);
    if (!result) throw std::runtime_error(std::string("Не найден виджет ") + name);
    return result;
}
void set(QWidget* widget, const char* name, const QString& value) { child<QLineEdit>(widget, name)->setText(value); }
void click(QWidget* widget, const char* name) { child<QPushButton>(widget, name)->click(); }
void fill(QWidget* dialog, const QString& first, const QString& last, const QString& birthday) {
    set(dialog, "firstNameEdit", first); set(dialog, "lastNameEdit", last);
    set(dialog, "patronymicEdit", "Иванович"); set(dialog, "addressEdit", "Санкт-Петербург, ул. Мира, 1");
    set(dialog, "emailEdit", "ivan1 @ example.ru");
    child<QCheckBox>(dialog, "hasBirthDate")->setChecked(true);
    child<QDateEdit>(dialog, "birthDateEdit")->setDate(QDate::fromString(birthday, Qt::ISODate));
    auto* phones = child<QTableWidget>(dialog, "phonesTable");
    qobject_cast<QLineEdit*>(phones->cellWidget(0, 1))->setText("8(812)123-45-67");
}
void modal(MainWindow& window, const char* button, const std::function<void(QWidget*)>& operation) {
    std::exception_ptr error;
    QTimer::singleShot(0, [&] {
        auto* dialog = QApplication::activeModalWidget();
        try { check(dialog != nullptr, "Ожидается модальное окно"); operation(dialog); }
        catch (...) { error = std::current_exception(); if (auto* d = qobject_cast<QDialog*>(dialog)) d->reject(); }
    });
    click(&window, button);
    if (error) std::rethrow_exception(error);
}
void screenshot(QWidget& widget, const QString& name) {
    const auto directory = qEnvironmentVariable("PHONEBOOK_SCREENSHOT_DIR");
    if (directory.isEmpty()) return;
    QDir().mkpath(directory);
    check(widget.grab().save(directory + "/" + name + ".png"), "Не удалось сохранить снимок тестового окна");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); app.setStyle("Fusion");
    try {
        QTemporaryDir directory; check(directory.isValid(), "Временный каталог");
        const auto path = std::filesystem::u8path((directory.path() + "/test.pb").toUtf8().toStdString());
        PhoneBookService service(std::make_unique<FileContactRepository>(path));
        MainWindow window(service, "файл (тестовые данные)"); window.show(); QApplication::processEvents();
        auto* table = child<QTableWidget>(&window, "contactsTable");
        check(table->rowCount() == 0, "Пустая таблица");
        modal(window, "addContactButton", [&](QWidget* dialog) {
            click(dialog, "saveContactButton");
            check(child<QLabel>(dialog, "validationError")->isVisible(), "Ошибка обязательных полей видна");
            fill(dialog, "Иван", "Иванов", "2000-02-29");
            click(dialog, "addPhoneButton");
            auto* phones = child<QTableWidget>(dialog, "phonesTable");
            qobject_cast<QLineEdit*>(phones->cellWidget(1, 1))->setText("+79001234567");
            qobject_cast<QComboBox*>(phones->cellWidget(1, 0))->setCurrentIndex(0);
            screenshot(*dialog, "contact-dialog");
            click(dialog, "saveContactButton");
        });
        check(table->rowCount() == 1 && service.all()[0].phones.size() == 2, "Добавление через Qt");
        modal(window, "addContactButton", [](QWidget* dialog) {
            fill(dialog, "Анна", "Смирнова", "1980-12-31"); click(dialog, "saveContactButton");
        });
        check(table->rowCount() == 2, "Второй контакт");
        screenshot(window, "main-window");
        set(&window, "filterLastName", "ИВАН"); set(&window, "filterEmail", "EXAMPLE");
        check(table->rowCount() == 1, "Qt поиск по двум полям");
        set(&window, "filterFirstName", "Анна"); check(table->rowCount() == 0, "Qt И-поиск");
        click(&window, "clearSearchButton"); check(table->rowCount() == 2, "Сброс фильтров");
        const int x = table->horizontalHeader()->sectionViewportPosition(5) + 10;
        QTest::mouseClick(table->horizontalHeader()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(x, 10));
        check(table->item(0, 5)->text() == "31.12.1980", "Qt сортировка дат по календарю");
        QTest::mouseClick(table->horizontalHeader()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(x, 10));
        check(table->item(0, 5)->text() == "29.02.2000", "Qt обратная сортировка дат");
        table->selectRow(0);
        modal(window, "editContactButton", [](QWidget* dialog) {
            set(dialog, "firstNameEdit", "Пётр"); set(dialog, "lastNameEdit", "Петров");
            set(dialog, "patronymicEdit", ""); set(dialog, "addressEdit", "Москва, дом 7");
            set(dialog, "emailEdit", "petr2@example.org"); child<QCheckBox>(dialog, "hasBirthDate")->setChecked(false);
            auto* phones = child<QTableWidget>(dialog, "phonesTable"); phones->setCurrentCell(1, 1);
            click(dialog, "removePhoneButton"); qobject_cast<QComboBox*>(phones->cellWidget(0, 0))->setCurrentIndex(2);
            qobject_cast<QLineEdit*>(phones->cellWidget(0, 1))->setText("89991234567");
            click(dialog, "saveContactButton");
        });
        SearchFilter filter; filter.firstName = "Пётр";
        const auto edited = service.query(filter);
        check(edited.size() == 1 && edited[0].lastName == "Петров" && edited[0].patronymic.empty(), "Qt правка ФИО");
        check(edited[0].birthDate.empty() && edited[0].email == "petr2@example.org" && edited[0].address == "Москва, дом 7", "Qt правка остальных полей");
        check(edited[0].phones.size() == 1 && edited[0].phones[0].type == PhoneType::Service && edited[0].phones[0].number == "+79991234567", "Qt правка номеров и типа");
        set(&window, "filterFirstName", "Пётр"); table->selectRow(0);
        modal(window, "deleteContactButton", [](QWidget* dialog) {
            auto* message = qobject_cast<QMessageBox*>(dialog); check(message != nullptr, "Подтверждение удаления");
            message->button(QMessageBox::No)->click();
        });
        check(service.all().size() == 2, "Отмена удаления");
        modal(window, "deleteContactButton", [](QWidget* dialog) {
            qobject_cast<QMessageBox*>(dialog)->button(QMessageBox::Yes)->click();
        });
        check(service.all().size() == 1 && table->rowCount() == 0, "Удаление выбранного контакта");
        check(FileContactRepository(path).load().size() == 1, "Qt изменения сохраняются в файл");
        std::cout << "PASS: Qt CRUD, проверки формы, несколько телефонов, фильтры, даты, отмена удаления; " << checks << " проверок\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
