#include "contact_dialog.hpp"
#include "phonebook/validator.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
QString q(const std::string& value) { return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size())); }
std::string s(const QString& value) { return value.toUtf8().toStdString(); }
QLineEdit* edit(const char* objectName, const std::string& text) {
    auto* result = new QLineEdit(q(text));
    result->setObjectName(objectName);
    result->setClearButtonEnabled(true);
    return result;
}
}
ContactDialog::ContactDialog(const phonebook::Contact& initial,
    std::function<void(phonebook::Contact)> save, QWidget* parent) : QDialog(parent), save_(std::move(save)) {
    setObjectName("contactDialog");
    setWindowTitle(initial.id ? "Редактирование контакта" : "Новый контакт");
    resize(680, 690);
    auto* layout = new QVBoxLayout(this);
    auto* hint = new QLabel("Заполните имя, фамилию, email и хотя бы один телефон. Поля со * обязательны.");
    hint->setWordWrap(true); layout->addWidget(hint);
    auto* form = new QFormLayout;
    first_ = edit("firstNameEdit", initial.firstName); last_ = edit("lastNameEdit", initial.lastName);
    patronymic_ = edit("patronymicEdit", initial.patronymic); address_ = edit("addressEdit", initial.address);
    email_ = edit("emailEdit", initial.email); email_->setPlaceholderText("ivan1@example.ru");
    form->addRow("Имя *", first_); form->addRow("Фамилия *", last_); form->addRow("Отчество", patronymic_);
    form->addRow("Адрес", address_); form->addRow("Email *", email_);
    hasDate_ = new QCheckBox("Указать дату рождения"); hasDate_->setObjectName("hasBirthDate");
    hasDate_->setChecked(!initial.birthDate.empty());
    date_ = new QDateEdit; date_->setObjectName("birthDateEdit"); date_->setDisplayFormat("dd.MM.yyyy");
    date_->setCalendarPopup(true); date_->setMinimumDate(QDate(1, 1, 1));
    date_->setMaximumDate(QDate::currentDate().addDays(-1));
    date_->setDate(initial.birthDate.empty() ? QDate(2000, 1, 1) : QDate::fromString(q(initial.birthDate), Qt::ISODate));
    date_->setEnabled(hasDate_->isChecked());
    connect(hasDate_, &QCheckBox::toggled, date_, &QWidget::setEnabled);
    form->addRow(hasDate_, date_); layout->addLayout(form);
    layout->addWidget(new QLabel("Телефоны *"));
    phones_ = new QTableWidget(0, 2); phones_->setObjectName("phonesTable");
    phones_->setHorizontalHeaderLabels({"Тип", "Номер"});
    phones_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    phones_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    phones_->setSelectionBehavior(QAbstractItemView::SelectRows);
    phones_->setSelectionMode(QAbstractItemView::SingleSelection);
    phones_->setMinimumHeight(130); layout->addWidget(phones_, 1);
    auto* phoneButtons = new QHBoxLayout;
    auto* add = new QPushButton("Добавить номер"); add->setObjectName("addPhoneButton");
    auto* remove = new QPushButton("Убрать выбранный"); remove->setObjectName("removePhoneButton");
    phoneButtons->addWidget(add); phoneButtons->addWidget(remove); phoneButtons->addStretch();
    layout->addLayout(phoneButtons);
    connect(add, &QPushButton::clicked, this, [this] { addPhone(); });
    connect(remove, &QPushButton::clicked, this, [this] { if (phones_->currentRow() >= 0) phones_->removeRow(phones_->currentRow()); });
    if (initial.phones.empty()) addPhone(); else for (const auto& phone : initial.phones) addPhone(phone);
    auto* examples = new QLabel("Например: +78121234567, 8(812)1234567 или +7(812)123-45-67.\nСохранённые номера приводятся к виду +7XXXXXXXXXX.");
    examples->setWordWrap(true); layout->addWidget(examples);
    error_ = new QLabel; error_->setObjectName("validationError"); error_->setWordWrap(true);
    error_->setStyleSheet("color: #b42318;"); error_->hide(); layout->addWidget(error_);
    for (auto* field : {first_, last_, patronymic_, address_, email_})
        connect(field, &QLineEdit::textChanged, this, [this] { error_->hide(); });
    connect(hasDate_, &QCheckBox::toggled, this, [this] { error_->hide(); });
    connect(date_, &QDateEdit::dateChanged, this, [this] { error_->hide(); });
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Save)->setObjectName("saveContactButton");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::submit);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttons);
}
void ContactDialog::addPhone(phonebook::PhoneNumber value) {
    const int row = phones_->rowCount(); phones_->insertRow(row);
    auto* type = new QComboBox;
    type->addItems({"Рабочий", "Домашний", "Служебный"}); type->setCurrentIndex(static_cast<int>(value.type));
    auto* number = edit("phoneNumberEdit", value.number); number->setPlaceholderText("+7(812)123-45-67");
    connect(number, &QLineEdit::textChanged, this, [this] { if (error_) error_->hide(); });
    phones_->setCellWidget(row, 0, type); phones_->setCellWidget(row, 1, number);
    phones_->setCurrentCell(row, 1);
}
void ContactDialog::submit() {
    try {
        phonebook::Contact c;
        c.firstName = s(first_->text()); c.lastName = s(last_->text()); c.patronymic = s(patronymic_->text());
        c.address = s(address_->text()); c.email = s(email_->text());
        if (hasDate_->isChecked()) c.birthDate = s(date_->date().toString(Qt::ISODate));
        for (int row = 0; row < phones_->rowCount(); ++row) {
            auto* type = qobject_cast<QComboBox*>(phones_->cellWidget(row, 0));
            auto* number = qobject_cast<QLineEdit*>(phones_->cellWidget(row, 1));
            c.phones.push_back({static_cast<phonebook::PhoneType>(type->currentIndex()), s(number->text())});
        }
        c = phonebook::Validator::contact(std::move(c));
        save_(std::move(c));
        accept();
    } catch (const std::exception& e) { error_->setText(q(e.what())); error_->show(); }
}
