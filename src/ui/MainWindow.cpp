#include "ui/MainWindow.h"

#include "ui/ContactDialog.h"

#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

namespace {

// Custom item for proper numeric / chronological sorting in QTableWidget
class SortableTableItem : public QTableWidgetItem {
public:
    SortableTableItem(const QString& text, const QVariant& sortKey)
        : QTableWidgetItem(text) {
        setData(Qt::UserRole, sortKey);
    }

    bool operator<(const QTableWidgetItem& other) const override {
        QVariant lhs = data(Qt::UserRole);
        QVariant rhs = other.data(Qt::UserRole);
        if (lhs.isValid() && rhs.isValid()) {
            if (lhs.typeId() == QMetaType::Int && rhs.typeId() == QMetaType::Int) {
                return lhs.toInt() < rhs.toInt();
            }
            return lhs.toString() < rhs.toString();
        }
        return QTableWidgetItem::operator<(other);
    }
};

} // namespace

MainWindow::MainWindow(PhoneBook& phoneBook, QWidget* parent)
    : QMainWindow(parent), phoneBook_(phoneBook) {
    setWindowTitle("Телефонный справочник");
    resize(1080, 640);
    setupUi();
    refreshTable();
}

void MainWindow::setupUi() {
    auto* central = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setSpacing(10);

    // Search panel (multi-field search)
    auto* searchGroup = new QGroupBox("Поиск по нескольким полям", this);
    auto* searchGrid = new QGridLayout(searchGroup);

    searchLastName_ = new QLineEdit(this);
    searchLastName_->setPlaceholderText("Фамилия");
    searchFirstName_ = new QLineEdit(this);
    searchFirstName_->setPlaceholderText("Имя");
    searchMiddleName_ = new QLineEdit(this);
    searchMiddleName_->setPlaceholderText("Отчество");
    searchPhone_ = new QLineEdit(this);
    searchPhone_->setPlaceholderText("Телефон");
    searchEmail_ = new QLineEdit(this);
    searchEmail_->setPlaceholderText("Email");
    searchAddress_ = new QLineEdit(this);
    searchAddress_->setPlaceholderText("Адрес");
    searchBirthDate_ = new QLineEdit(this);
    searchBirthDate_->setPlaceholderText("Дата (ДД.ММ.ГГГГ)");

    auto* resetSearchBtn = new QPushButton("Сбросить", this);

    searchGrid->addWidget(new QLabel("Фамилия:", this), 0, 0);
    searchGrid->addWidget(searchLastName_, 0, 1);
    searchGrid->addWidget(new QLabel("Имя:", this), 0, 2);
    searchGrid->addWidget(searchFirstName_, 0, 3);
    searchGrid->addWidget(new QLabel("Отчество:", this), 0, 4);
    searchGrid->addWidget(searchMiddleName_, 0, 5);
    searchGrid->addWidget(new QLabel("Телефон:", this), 0, 6);
    searchGrid->addWidget(searchPhone_, 0, 7);

    searchGrid->addWidget(new QLabel("Email:", this), 1, 0);
    searchGrid->addWidget(searchEmail_, 1, 1);
    searchGrid->addWidget(new QLabel("Адрес:", this), 1, 2);
    searchGrid->addWidget(searchAddress_, 1, 3, 1, 3);
    searchGrid->addWidget(new QLabel("Дата рожд.:", this), 1, 6);
    searchGrid->addWidget(searchBirthDate_, 1, 7);
    searchGrid->addWidget(resetSearchBtn, 0, 8, 2, 1);

    rootLayout->addWidget(searchGroup);

    // Action & sort bar
    auto* controlsLayout = new QHBoxLayout();
    auto* addBtn = new QPushButton("Добавить контакт", this);
    auto* editBtn = new QPushButton("Редактировать", this);
    auto* deleteBtn = new QPushButton("Удалить", this);

    sortFieldCombo_ = new QComboBox(this);
    sortFieldCombo_->addItem("ID", 0);
    sortFieldCombo_->addItem("Фамилия", 1);
    sortFieldCombo_->addItem("Имя", 2);
    sortFieldCombo_->addItem("Отчество", 3);
    sortFieldCombo_->addItem("Дата рождения", 4);
    sortFieldCombo_->addItem("Email", 5);
    sortFieldCombo_->addItem("Адрес", 7);
    sortFieldCombo_->setCurrentIndex(1);

    sortOrderCombo_ = new QComboBox(this);
    sortOrderCombo_->addItem("По возрастанию", static_cast<int>(Qt::AscendingOrder));
    sortOrderCombo_->addItem("По убыванию", static_cast<int>(Qt::DescendingOrder));

    auto* sortBtn = new QPushButton("Сортировать", this);

    controlsLayout->addWidget(addBtn);
    controlsLayout->addWidget(editBtn);
    controlsLayout->addWidget(deleteBtn);
    controlsLayout->addStretch(1);
    controlsLayout->addWidget(new QLabel("Сортировка:", this));
    controlsLayout->addWidget(sortFieldCombo_);
    controlsLayout->addWidget(sortOrderCombo_);
    controlsLayout->addWidget(sortBtn);

    rootLayout->addLayout(controlsLayout);

    // Contacts table
    table_ = new QTableWidget(0, 8, this);
    table_->setHorizontalHeaderLabels({
        "ID", "Фамилия", "Имя", "Отчество",
        "Дата рождения", "Email", "Телефоны", "Адрес"
    });
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setAlternatingRowColors(true);
    table_->setWordWrap(true);
    table_->setSortingEnabled(true);
    table_->horizontalHeader()->setSortIndicator(0, Qt::AscendingOrder);
    table_->verticalHeader()->setVisible(false);

    auto* header = table_->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::Interactive);
    header->setSectionResizeMode(2, QHeaderView::Interactive);
    header->setSectionResizeMode(3, QHeaderView::Interactive);
    header->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(5, QHeaderView::Interactive);
    header->setSectionResizeMode(6, QHeaderView::Stretch);
    header->setSectionResizeMode(7, QHeaderView::Stretch);
    table_->setColumnWidth(1, 130);
    table_->setColumnWidth(2, 110);
    table_->setColumnWidth(3, 130);
    table_->setColumnWidth(5, 170);

    rootLayout->addWidget(table_, 1);
    setCentralWidget(central);

    statusLabel_ = new QLabel(this);
    statusBar()->addWidget(statusLabel_, 1);

    // Signals
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddContact);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEditContact);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteContact);
    connect(resetSearchBtn, &QPushButton::clicked, this, &MainWindow::onResetSearch);
    connect(sortBtn, &QPushButton::clicked, this, &MainWindow::onSortRequested);
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int) {
        onEditContact();
    });

    auto connectSearch = [this](QLineEdit* edit) {
        connect(edit, &QLineEdit::textChanged, this, &MainWindow::refreshTable);
    };
    connectSearch(searchLastName_);
    connectSearch(searchFirstName_);
    connectSearch(searchMiddleName_);
    connectSearch(searchPhone_);
    connectSearch(searchEmail_);
    connectSearch(searchAddress_);
    connectSearch(searchBirthDate_);
}

SearchFilter MainWindow::currentFilter() const {
    SearchFilter filter;
    filter.lastName = searchLastName_->text().toStdString();
    filter.firstName = searchFirstName_->text().toStdString();
    filter.middleName = searchMiddleName_->text().toStdString();
    filter.phone = searchPhone_->text().toStdString();
    filter.email = searchEmail_->text().toStdString();
    filter.address = searchAddress_->text().toStdString();
    filter.birthDate = searchBirthDate_->text().toStdString();
    return filter;
}

int MainWindow::selectedContactId() const {
    int row = table_->currentRow();
    if (row < 0) {
        return -1;
    }
    auto* idItem = table_->item(row, 0);
    if (!idItem) {
        return -1;
    }
    return idItem->data(Qt::UserRole).toInt();
}

void MainWindow::refreshTable() {
    bool sortingWasEnabled = table_->isSortingEnabled();
    table_->setSortingEnabled(false);

    std::vector<Contact> contacts = phoneBook_.search(currentFilter());
    table_->setRowCount(static_cast<int>(contacts.size()));

    for (int row = 0; row < static_cast<int>(contacts.size()); ++row) {
        const Contact& c = contacts[static_cast<std::size_t>(row)];

        auto* idItem = new SortableTableItem(QString::number(c.id()), c.id());
        idItem->setTextAlignment(Qt::AlignCenter);

        auto* birthItem = new SortableTableItem(
            QString::fromStdString(c.birthDate().toString()),
            QString::fromStdString(c.birthDate().toIsoString())
        );
        birthItem->setTextAlignment(Qt::AlignCenter);

        table_->setItem(row, 0, idItem);
        table_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(c.lastName())));
        table_->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(c.firstName())));
        table_->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(c.middleName())));
        table_->setItem(row, 4, birthItem);
        table_->setItem(row, 5, new QTableWidgetItem(QString::fromStdString(c.email())));
        table_->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(c.phonesAsString())));
        table_->setItem(row, 7, new QTableWidgetItem(QString::fromStdString(c.address())));
    }

    table_->setSortingEnabled(sortingWasEnabled);
    table_->resizeRowsToContents();

    statusLabel_->setText(QString("Хранилище: %1   |   Показано записей: %2 из %3")
                              .arg(QString::fromStdString(phoneBook_.storageDescription()))
                              .arg(contacts.size())
                              .arg(phoneBook_.getAll().size()));
}

void MainWindow::onAddContact() {
    ContactDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    Contact contact = dialog.contact();
    std::string error;
    try {
        if (!phoneBook_.addContact(contact, error)) {
            QMessageBox::warning(this, "Ошибка добавления", QString::fromStdString(error));
            return;
        }
        refreshTable();
    } catch (const std::exception& ex) {
        QMessageBox::critical(this, "Ошибка хранилища", QString::fromStdString(ex.what()));
    }
}

void MainWindow::onEditContact() {
    int id = selectedContactId();
    if (id < 0) {
        QMessageBox::information(this, "Редактирование", "Выберите контакт в таблице.");
        return;
    }

    const Contact* existing = phoneBook_.findById(id);
    if (!existing) {
        return;
    }

    ContactDialog dialog(*existing, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    Contact updated = dialog.contact();
    std::string error;
    try {
        if (!phoneBook_.updateContact(updated, error)) {
            QMessageBox::warning(this, "Ошибка обновления", QString::fromStdString(error));
            return;
        }
        refreshTable();
    } catch (const std::exception& ex) {
        QMessageBox::critical(this, "Ошибка хранилища", QString::fromStdString(ex.what()));
    }
}

void MainWindow::onDeleteContact() {
    int id = selectedContactId();
    if (id < 0) {
        QMessageBox::information(this, "Удаление", "Выберите контакт в таблице.");
        return;
    }

    auto reply = QMessageBox::question(
        this,
        "Подтверждение удаления",
        QString("Удалить контакт с ID %1?").arg(id),
        QMessageBox::Yes | QMessageBox::No
    );
    if (reply != QMessageBox::Yes) {
        return;
    }

    try {
        phoneBook_.removeContact(id);
        refreshTable();
    } catch (const std::exception& ex) {
        QMessageBox::critical(this, "Ошибка хранилища", QString::fromStdString(ex.what()));
    }
}

void MainWindow::onResetSearch() {
    searchLastName_->clear();
    searchFirstName_->clear();
    searchMiddleName_->clear();
    searchPhone_->clear();
    searchEmail_->clear();
    searchAddress_->clear();
    searchBirthDate_->clear();
}

void MainWindow::onSortRequested() {
    int column = sortFieldCombo_->currentData().toInt();
    Qt::SortOrder order = static_cast<Qt::SortOrder>(sortOrderCombo_->currentData().toInt());
    table_->sortItems(column, order);
}
