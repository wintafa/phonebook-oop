#pragma once
#include "phonebook/service.hpp"
#include <QMainWindow>
#include <array>

class QLineEdit;
class QTableWidget;
class QPushButton;
class MainWindow final : public QMainWindow {
    phonebook::PhoneBookService& service_;
    std::array<QLineEdit*, 7> filters_{};
    QTableWidget* table_;
    QPushButton *edit_, *remove_;
    phonebook::Field sortBy_ = phonebook::Field::LastName;
    bool ascending_ = true;
    void refresh();
    void addContact();
    void editContact();
    void removeContact();
    std::int64_t selectedId() const;
public:
    MainWindow(phonebook::PhoneBookService& service, const QString& storageLabel, QWidget* parent = nullptr);
};
