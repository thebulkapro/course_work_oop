#ifndef PHONEBOOK_UI_CONTACTDIALOG_H
#define PHONEBOOK_UI_CONTACTDIALOG_H

#include "model/Contact.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;
class QTableWidget;

class ContactDialog : public QDialog {
    Q_OBJECT

public:
    explicit ContactDialog(QWidget* parent = nullptr);
    explicit ContactDialog(const Contact& contact, QWidget* parent = nullptr);

    Contact contact() const;

private slots:
    void onAddPhone();
    void onRemovePhone();
    void onAccept();

private:
    void setupUi();
    void populateFromContact(const Contact& contact);
    void appendPhoneRow(const PhoneNumber& phone);

    int contactId_ = 0;
    Contact resultContact_;

    QLineEdit* lastNameEdit_ = nullptr;
    QLineEdit* firstNameEdit_ = nullptr;
    QLineEdit* middleNameEdit_ = nullptr;
    QLineEdit* addressEdit_ = nullptr;
    QCheckBox* hasBirthDateCheck_ = nullptr;
    QDateEdit* birthDateEdit_ = nullptr;
    QLineEdit* emailEdit_ = nullptr;

    QTableWidget* phonesTable_ = nullptr;
    QComboBox* phoneTypeCombo_ = nullptr;
    QLineEdit* phoneNumberEdit_ = nullptr;
};

#endif // PHONEBOOK_UI_CONTACTDIALOG_H
