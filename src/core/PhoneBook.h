#ifndef PHONEBOOK_CORE_PHONEBOOK_H
#define PHONEBOOK_CORE_PHONEBOOK_H

#include "model/Contact.h"
#include "storage/IContactStorage.h"

#include <memory>
#include <string>
#include <vector>

enum class SortField {
    Id,
    LastName,
    FirstName,
    MiddleName,
    Address,
    BirthDate,
    Email
};

struct SearchFilter {
    std::string firstName;
    std::string lastName;
    std::string middleName;
    std::string address;
    std::string birthDate;
    std::string email;
    std::string phone;

    bool isEmpty() const;
};

class PhoneBook {
public:
    explicit PhoneBook(std::unique_ptr<IContactStorage> storage);

    void reload();

    bool addContact(Contact& contact, std::string& errorMessage);
    bool updateContact(Contact contact, std::string& errorMessage);
    bool removeContact(int id);

    const Contact* findById(int id) const;
    const std::vector<Contact>& getAll() const;

    std::vector<Contact> sortBy(SortField field, bool ascending = true) const;
    std::vector<Contact> search(const SearchFilter& filter) const;

    std::string storageDescription() const;

private:
    static bool containsIgnoreCase(const std::string& haystack, const std::string& needle);

    std::unique_ptr<IContactStorage> storage_;
    std::vector<Contact> contacts_;
};

#endif // PHONEBOOK_CORE_PHONEBOOK_H
