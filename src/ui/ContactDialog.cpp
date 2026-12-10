#include "ui/ContactDialog.h"

#include "validation/Validator.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ContactDialog::ContactDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle("Новый контакт");
    setupUi();
}

ContactDialog::ContactDialog(const Contact& contact, QWidget* parent)
    : QDialog(parent), contactId_(contact.id()), resultContact_(contact) {
    setWindowTitle("Редактирование контакта");
    setupUi();
    populateFromContact(contact);
}

Contact ContactDialog::contact() const {
    return resultContact_;
}

void ContactDialog::setupUi() {
    setMinimumWidth(520);

    auto* mainLayout = new QVBoxLayout(this);
    auto* formLayout = new QFormLayout();

    lastNameEdit_ = new QLineEdit(this);
    lastNameEdit_->setPlaceholderText("Например: Петров");
    firstNameEdit_ = new QLineEdit(this);
    firstNameEdit_->setPlaceholderText("Например: Иван");
    middleNameEdit_ = new QLineEdit(this);
    middleNameEdit_->setPlaceholderText("Необязательно");
    addressEdit_ = new QLineEdit(this);
    addressEdit_->setPlaceholderText("Город, улица, дом");
    emailEdit_ = new QLineEdit(this);
    emailEdit_->setPlaceholderText("ivan2005@spbstu.ru");

    auto* birthRow = new QWidget(this);
    auto* birthLayout = new QHBoxLayout(birthRow);
    birthLayout->setContentsMargins(0, 0, 0, 0);

    hasBirthDateCheck_ = new QCheckBox("Указать", this);
    birthDateEdit_ = new QDateEdit(this);
    birthDateEdit_->setDisplayFormat("dd.MM.yyyy");
    birthDateEdit_->setCalendarPopup(true);
    birthDateEdit_->setMaximumDate(QDate::currentDate().addDays(-1));
    birthDateEdit_->setDate(QDate(2000, 1, 1));
    birthDateEdit_->setEnabled(false);

    connect(hasBirthDateCheck_, &QCheckBox::toggled, birthDateEdit_, &QDateEdit::setEnabled);

    birthLayout->addWidget(hasBirthDateCheck_);
    birthLayout->addWidget(birthDateEdit_, 1);

    formLayout->addRow("Фамилия*:", lastNameEdit_);
    formLayout->addRow("Имя*:", firstNameEdit_);
    formLayout->addRow("Отчество:", middleNameEdit_);
    formLayout->addRow("Адрес:", addressEdit_);
    formLayout->addRow("Дата рождения:", birthRow);
    formLayout->addRow("Email*:", emailEdit_);

    mainLayout->addLayout(formLayout);

    // Phones section
    auto* phonesGroup = new QGroupBox("Телефонные номера* (минимум 1)", this);
    auto* phonesLayout = new QVBoxLayout(phonesGroup);

    phonesTable_ = new QTableWidget(0, 2, this);
    phonesTable_->setHorizontalHeaderLabels({"Тип", "Номер"});
    phonesTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    phonesTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    phonesTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    phonesTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    phonesTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    phonesTable_->setMinimumHeight(120);
    phonesLayout->addWidget(phonesTable_);

    auto* addPhoneRow = new QHBoxLayout();
    phoneTypeCombo_ = new QComboBox(this);
    phoneTypeCombo_->addItem("Рабочий", static_cast<int>(PhoneType::Work));
    phoneTypeCombo_->addItem("Домашний", static_cast<int>(PhoneType::Home));
    phoneTypeCombo_->addItem("Служебный", static_cast<int>(PhoneType::Service));

    phoneNumberEdit_ = new QLineEdit(this);
    phoneNumberEdit_->setPlaceholderText("+7(812)123-45-67 или 88121234567");

    auto* addPhoneBtn = new QPushButton("Добавить", this);
    auto* removePhoneBtn = new QPushButton("Удалить", this);

    connect(addPhoneBtn, &QPushButton::clicked, this, &ContactDialog::onAddPhone);
    connect(removePhoneBtn, &QPushButton::clicked, this, &ContactDialog::onRemovePhone);

    addPhoneRow->addWidget(phoneTypeCombo_);
    addPhoneRow->addWidget(phoneNumberEdit_, 1);
    addPhoneRow->addWidget(addPhoneBtn);
    addPhoneRow->addWidget(removePhoneBtn);

    phonesLayout->addLayout(addPhoneRow);

    auto* hintLabel = new QLabel(
        "Допустимые форматы: +78121234567, 88121234567, +7(812)1234567, "
        "8(812)1234567, +7(812)123-45-67, 8(812)123-45-67",
        this
    );
    hintLabel->setWordWrap(true);
    hintLabel->setStyleSheet("color: gray; font-size: 11px;");
    phonesLayout->addWidget(hintLabel);

    mainLayout->addWidget(phonesGroup);

    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this
    );
    buttonBox->button(QDialogButtonBox::Ok)->setText("Сохранить");
    buttonBox->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttonBox, &QDialogButtonBox::accepted, this, &ContactDialog::onAccept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    mainLayout->addWidget(buttonBox);
}

void ContactDialog::populateFromContact(const Contact& contact) {
    lastNameEdit_->setText(QString::fromStdString(contact.lastName()));
    firstNameEdit_->setText(QString::fromStdString(contact.firstName()));
    middleNameEdit_->setText(QString::fromStdString(contact.middleName()));
    addressEdit_->setText(QString::fromStdString(contact.address()));
    emailEdit_->setText(QString::fromStdString(contact.email()));

    if (!contact.birthDate().isEmpty()) {
        hasBirthDateCheck_->setChecked(true);
        birthDateEdit_->setDate(QDate(
            contact.birthDate().year(),
            contact.birthDate().month(),
            contact.birthDate().day()
        ));
    } else {
        hasBirthDateCheck_->setChecked(false);
    }

    phonesTable_->setRowCount(0);
    for (const auto& phone : contact.phones()) {
        appendPhoneRow(phone);
    }
}

void ContactDialog::appendPhoneRow(const PhoneNumber& phone) {
    int row = phonesTable_->rowCount();
    phonesTable_->insertRow(row);

    auto* typeItem = new QTableWidgetItem(QString::fromStdString(phoneTypeToRussian(phone.type)));
    typeItem->setData(Qt::UserRole, static_cast<int>(phone.type));
    auto* numberItem = new QTableWidgetItem(QString::fromStdString(phone.number));

    phonesTable_->setItem(row, 0, typeItem);
    phonesTable_->setItem(row, 1, numberItem);
}

void ContactDialog::onAddPhone() {
    std::string rawNumber = phoneNumberEdit_->text().toStdString();
    if (!Validator::isValidPhone(rawNumber)) {
        QMessageBox::warning(
            this,
            "Некорректный номер",
            "Номер телефона не соответствует допустимым форматам.\n"
            "Примеры: +78121234567, 8(812)1234567, +7(812)123-45-67."
        );
        return;
    }

    PhoneType type = static_cast<PhoneType>(phoneTypeCombo_->currentData().toInt());
    appendPhoneRow(PhoneNumber{type, Validator::normalizePhone(rawNumber)});
    phoneNumberEdit_->clear();
}

void ContactDialog::onRemovePhone() {
    int row = phonesTable_->currentRow();
    if (row >= 0) {
        phonesTable_->removeRow(row);
    }
}

void ContactDialog::onAccept() {
    // If user typed a phone into the input field without clicking "Добавить", try adding it.
    if (!phoneNumberEdit_->text().trimmed().isEmpty()) {
        std::string rawNumber = phoneNumberEdit_->text().toStdString();
        if (!Validator::isValidPhone(rawNumber)) {
            QMessageBox::warning(
                this,
                "Некорректный номер",
                "Введённый номер телефона не соответствует допустимым форматам."
            );
            return;
        }
        PhoneType type = static_cast<PhoneType>(phoneTypeCombo_->currentData().toInt());
        appendPhoneRow(PhoneNumber{type, Validator::normalizePhone(rawNumber)});
        phoneNumberEdit_->clear();
    }

    Contact candidate;
    candidate.setId(contactId_);
    candidate.setLastName(lastNameEdit_->text().toStdString());
    candidate.setFirstName(firstNameEdit_->text().toStdString());
    candidate.setMiddleName(middleNameEdit_->text().toStdString());
    candidate.setAddress(addressEdit_->text().toStdString());
    candidate.setEmail(emailEdit_->text().toStdString());

    if (hasBirthDateCheck_->isChecked()) {
        QDate qd = birthDateEdit_->date();
        candidate.setBirthDate(Date(qd.day(), qd.month(), qd.year()));
    } else {
        candidate.setBirthDate(Date());
    }

    for (int row = 0; row < phonesTable_->rowCount(); ++row) {
        auto* typeItem = phonesTable_->item(row, 0);
        auto* numberItem = phonesTable_->item(row, 1);
        if (typeItem && numberItem) {
            PhoneType type = static_cast<PhoneType>(typeItem->data(Qt::UserRole).toInt());
            candidate.addPhone(PhoneNumber{type, numberItem->text().toStdString()});
        }
    }

    std::string errorMessage;
    if (!Validator::validateAndNormalizeContact(candidate, errorMessage)) {
        QMessageBox::warning(this, "Ошибка валидации", QString::fromStdString(errorMessage));
        return;
    }

    resultContact_ = candidate;
    accept();
}
