#pragma once
#include "phonebook/contact.hpp"
#include <QDialog>
#include <functional>

class QLineEdit;
class QDateEdit;
class QCheckBox;
class QTableWidget;
class QLabel;
class ContactDialog final : public QDialog {
    QLineEdit *first_, *last_, *patronymic_, *address_, *email_;
    QDateEdit* date_;
    QCheckBox* hasDate_;
    QTableWidget* phones_;
    QLabel* error_ = nullptr;
    std::function<void(phonebook::Contact)> save_;
    void addPhone(phonebook::PhoneNumber value = {});
    void submit();
public:
    explicit ContactDialog(const phonebook::Contact& initial,
                           std::function<void(phonebook::Contact)> save, QWidget* parent = nullptr);
};
