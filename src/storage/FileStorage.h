#ifndef PHONEBOOK_STORAGE_FILESTORAGE_H
#define PHONEBOOK_STORAGE_FILESTORAGE_H

#include "storage/IContactStorage.h"

#include <string>
#include <vector>

class FileStorage : public IContactStorage {
public:
    explicit FileStorage(std::string filePath);

    std::vector<Contact> loadAll() override;
    int add(Contact& contact) override;
    bool update(const Contact& contact) override;
    bool remove(int id) override;
    std::string description() const override;

private:
    bool saveAll(const std::vector<Contact>& contacts) const;
    static std::string escapeValue(const std::string& value);
    static std::string unescapeValue(const std::string& value);

    std::string filePath_;
};

#endif // PHONEBOOK_STORAGE_FILESTORAGE_H
