#include "main_window.hpp"
#include "contact_dialog.hpp"
#include "phonebook/validator.hpp"
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace {
QString q(const std::string& value) { return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size())); }
std::string s(const QString& value) { return value.toUtf8().toStdString(); }
}
MainWindow::MainWindow(phonebook::PhoneBookService& service, const QString& storageLabel, QWidget* parent)
    : QMainWindow(parent), service_(service) {
    setObjectName("mainWindow"); setWindowTitle("Телефонный справочник"); resize(1180, 740);
    auto* central = new QWidget; setCentralWidget(central);
    auto* layout = new QVBoxLayout(central); layout->setContentsMargins(20, 20, 20, 14); layout->setSpacing(12);
    auto* title = new QLabel("Телефонный справочник");
    QFont titleFont = title->font(); titleFont.setPointSize(22); titleFont.setBold(true); title->setFont(titleFont);
    layout->addWidget(title);
    layout->addWidget(new QLabel("Добавляйте контакты, ищите по нескольким полям и нажимайте заголовки таблицы для сортировки."));
    auto* actions = new QHBoxLayout;
    auto* add = new QPushButton("Добавить контакт"); add->setObjectName("addContactButton");
    edit_ = new QPushButton("Редактировать"); edit_->setObjectName("editContactButton");
    remove_ = new QPushButton("Удалить"); remove_->setObjectName("deleteContactButton");
    auto* clear = new QPushButton("Сбросить поиск"); clear->setObjectName("clearSearchButton");
    actions->addWidget(add); actions->addWidget(edit_); actions->addWidget(remove_); actions->addStretch(); actions->addWidget(clear);
    layout->addLayout(actions);
    auto* search = new QGridLayout;
    const QStringList labels = {"Фамилия", "Имя", "Отчество", "Адрес", "Дата рождения", "Email", "Телефон"};
    const char* names[] = {"filterLastName", "filterFirstName", "filterPatronymic", "filterAddress", "filterBirthDate", "filterEmail", "filterPhone"};
    for (int i = 0; i < 7; ++i) {
        auto* field = new QLineEdit; field->setObjectName(names[i]); field->setClearButtonEnabled(true);
        field->setPlaceholderText(i == 4 ? "Часть ДД.ММ.ГГГГ" : "Любая часть значения");
        filters_[static_cast<std::size_t>(i)] = field;
        const int row = i / 4 * 2, col = i % 4;
        search->addWidget(new QLabel(labels[i]), row, col); search->addWidget(field, row + 1, col);
        connect(field, &QLineEdit::textChanged, this, [this] { refresh(); });
    }
    search->addWidget(new QLabel("Заполненные поля работают вместе (И)."), 3, 3);
    layout->addLayout(search);
    table_ = new QTableWidget(0, 8); table_->setObjectName("contactsTable");
    table_->setHorizontalHeaderLabels({"ID", "Фамилия", "Имя", "Отчество", "Адрес", "Дата рождения", "Email", "Телефоны"});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers); table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection); table_->setAlternatingRowColors(true);
    table_->verticalHeader()->hide(); table_->verticalHeader()->setDefaultSectionSize(54);
    table_->horizontalHeader()->setStretchLastSection(true); table_->horizontalHeader()->setSortIndicatorShown(true);
    table_->horizontalHeader()->setSortIndicator(1, Qt::AscendingOrder);
    table_->setColumnWidth(0, 55); table_->setColumnWidth(1, 130); table_->setColumnWidth(2, 110);
    table_->setColumnWidth(3, 130); table_->setColumnWidth(4, 180); table_->setColumnWidth(5, 120); table_->setColumnWidth(6, 180);
    layout->addWidget(table_, 1);
    auto* footer = new QLabel("Хранилище: " + storageLabel + ". Изменения сохраняются сразу."); footer->setWordWrap(true); layout->addWidget(footer);
    connect(add, &QPushButton::clicked, this, &MainWindow::addContact);
    connect(edit_, &QPushButton::clicked, this, &MainWindow::editContact);
    connect(remove_, &QPushButton::clicked, this, &MainWindow::removeContact);
    connect(clear, &QPushButton::clicked, this, [this] { for (auto* field : filters_) field->clear(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this] { editContact(); });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] {
        const bool selected = selectedId() > 0; edit_->setEnabled(selected); remove_->setEnabled(selected);
    });
    connect(table_->horizontalHeader(), &QHeaderView::sectionClicked, this, [this](int column) {
        if (column == 0) return;
        const auto field = static_cast<phonebook::Field>(column - 1);
        ascending_ = field == sortBy_ ? !ascending_ : true; sortBy_ = field;
        table_->horizontalHeader()->setSortIndicator(column, ascending_ ? Qt::AscendingOrder : Qt::DescendingOrder);
        refresh();
    });
    refresh();
}
std::int64_t MainWindow::selectedId() const {
    const auto* item = table_->item(table_->currentRow(), 0);
    return item ? item->data(Qt::UserRole).toLongLong() : 0;
}
void MainWindow::refresh() {
    const auto selected = selectedId();
    phonebook::SearchFilter f;
    f.lastName = s(filters_[0]->text()); f.firstName = s(filters_[1]->text()); f.patronymic = s(filters_[2]->text());
    f.address = s(filters_[3]->text()); f.birthDate = s(filters_[4]->text()); f.email = s(filters_[5]->text()); f.phone = s(filters_[6]->text());
    try {
        const auto contacts = service_.query(f, sortBy_, ascending_);
        table_->setRowCount(0);
        for (const auto& c : contacts) {
            const int row = table_->rowCount(); table_->insertRow(row);
            auto* id = new QTableWidgetItem(QString::number(c.id)); id->setData(Qt::UserRole, QVariant::fromValue<qlonglong>(c.id));
            table_->setItem(row, 0, id);
            for (int col = 1; col < 8; ++col) {
                const auto text = col == 5 ? phonebook::displayDate(c.birthDate) : phonebook::fieldValue(c, static_cast<phonebook::Field>(col - 1));
                auto* item = new QTableWidgetItem(q(text)); item->setToolTip(q(text)); table_->setItem(row, col, item);
            }
            if (c.id == selected) table_->selectRow(row);
        }
        const bool hasSelection = selectedId() > 0; edit_->setEnabled(hasSelection); remove_->setEnabled(hasSelection);
        statusBar()->showMessage(QString("Показано %1 из %2").arg(contacts.size()).arg(service_.all().size()));
    } catch (const std::exception& e) { statusBar()->showMessage(q(e.what())); }
}
void MainWindow::addContact() {
    ContactDialog dialog({}, [this](phonebook::Contact c) { service_.add(std::move(c)); }, this);
    if (dialog.exec() == QDialog::Accepted) refresh();
}
void MainWindow::editContact() {
    const auto id = selectedId();
    const auto& all = service_.all();
    const auto found = std::find_if(all.begin(), all.end(), [id](const phonebook::Contact& c) { return c.id == id; });
    if (found == all.end()) return;
    ContactDialog dialog(*found, [this, id](phonebook::Contact c) { service_.update(id, std::move(c)); }, this);
    if (dialog.exec() == QDialog::Accepted) refresh();
}
void MainWindow::removeContact() {
    const auto id = selectedId();
    if (id == 0) return;
    if (QMessageBox::question(this, "Удаление контакта", "Удалить выбранный контакт?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    try { service_.remove(id); refresh(); }
    catch (const std::exception& e) { QMessageBox::warning(this, "Не удалось удалить", q(e.what())); }
}
