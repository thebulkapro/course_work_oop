#ifndef PHONEBOOK_UI_CONSOLEUI_H
#define PHONEBOOK_UI_CONSOLEUI_H

#include "core/PhoneBook.h"

#include <string>
#include <vector>

class ConsoleUI {
public:
    explicit ConsoleUI(PhoneBook& phoneBook);

    void run();

private:
    void printMenu() const;
    void printContacts(const std::vector<Contact>& contacts) const;
    void handleAdd();
    void handleEdit();
    void handleDelete();
    void handleSort();
    void handleSearch();

    std::string readLine(const std::string& prompt) const;
    PhoneType readPhoneType() const;
    std::vector<PhoneNumber> readPhones(const std::vector<PhoneNumber>* existing = nullptr) const;

    PhoneBook& phoneBook_;
};

#endif // PHONEBOOK_UI_CONSOLEUI_H
