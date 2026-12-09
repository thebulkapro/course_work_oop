#ifndef PHONEBOOK_STORAGE_ICONTACTSTORAGE_H
#define PHONEBOOK_STORAGE_ICONTACTSTORAGE_H

#include "model/Contact.h"

#include <string>
#include <vector>

class IContactStorage {
public:
    virtual ~IContactStorage() = default;

    virtual std::vector<Contact> loadAll() = 0;
    virtual int add(Contact& contact) = 0;
    virtual bool update(const Contact& contact) = 0;
    virtual bool remove(int id) = 0;
    virtual std::string description() const = 0;
};

#endif // PHONEBOOK_STORAGE_ICONTACTSTORAGE_H
