#ifndef PHONEBOOK_UI_MAINWINDOW_H
#define PHONEBOOK_UI_MAINWINDOW_H

#include "core/PhoneBook.h"

#include <QMainWindow>

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(PhoneBook& phoneBook, QWidget* parent = nullptr);

private slots:
    void onAddContact();
    void onEditContact();
    void onDeleteContact();
    void onResetSearch();
    void onSortRequested();
    void refreshTable();

private:
    void setupUi();
    SearchFilter currentFilter() const;
    int selectedContactId() const;

    PhoneBook& phoneBook_;

    QLineEdit* searchLastName_ = nullptr;
    QLineEdit* searchFirstName_ = nullptr;
    QLineEdit* searchMiddleName_ = nullptr;
    QLineEdit* searchPhone_ = nullptr;
    QLineEdit* searchEmail_ = nullptr;
    QLineEdit* searchAddress_ = nullptr;
    QLineEdit* searchBirthDate_ = nullptr;

    QComboBox* sortFieldCombo_ = nullptr;
    QComboBox* sortOrderCombo_ = nullptr;

    QTableWidget* table_ = nullptr;
    QLabel* statusLabel_ = nullptr;
};

#endif // PHONEBOOK_UI_MAINWINDOW_H
