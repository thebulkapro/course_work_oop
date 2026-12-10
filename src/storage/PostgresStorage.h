#ifndef PHONEBOOK_STORAGE_POSTGRESSTORAGE_H
#define PHONEBOOK_STORAGE_POSTGRESSTORAGE_H

#include "storage/IContactStorage.h"

#include <libpq-fe.h>

#include <string>
#include <vector>

class PostgresStorage : public IContactStorage {
public:
    explicit PostgresStorage(std::string connInfo);
    ~PostgresStorage() override;

    PostgresStorage(const PostgresStorage&) = delete;
    PostgresStorage& operator=(const PostgresStorage&) = delete;

    std::vector<Contact> loadAll() override;
    int add(Contact& contact) override;
    bool update(const Contact& contact) override;
    bool remove(int id) override;
    std::string description() const override;

private:
    void ensureConnected();
    void ensureSchema();
    void execSimple(const char* sql);

    std::string connInfo_;
    PGconn* conn_ = nullptr;
};

#endif // PHONEBOOK_STORAGE_POSTGRESSTORAGE_H
