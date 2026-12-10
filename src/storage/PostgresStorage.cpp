#include "storage/PostgresStorage.h"

#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace {

struct PgResultDeleter {
    void operator()(PGresult* res) const {
        if (res != nullptr) {
            PQclear(res);
        }
    }
};

using PgResultPtr = std::unique_ptr<PGresult, PgResultDeleter>;

} // namespace

PostgresStorage::PostgresStorage(std::string connInfo)
    : connInfo_(std::move(connInfo)) {
    ensureConnected();
    ensureSchema();
}

PostgresStorage::~PostgresStorage() {
    if (conn_ != nullptr) {
        PQfinish(conn_);
        conn_ = nullptr;
    }
}

void PostgresStorage::ensureConnected() {
    if (conn_ != nullptr && PQstatus(conn_) == CONNECTION_OK) {
        return;
    }
    if (conn_ != nullptr) {
        PQfinish(conn_);
        conn_ = nullptr;
    }
    conn_ = PQconnectdb(connInfo_.c_str());
    if (conn_ == nullptr || PQstatus(conn_) != CONNECTION_OK) {
        std::string err = conn_ ? PQerrorMessage(conn_) : "Не удалось выделить память для PGconn";
        if (conn_ != nullptr) {
            PQfinish(conn_);
            conn_ = nullptr;
        }
        throw std::runtime_error("Ошибка подключения к PostgreSQL: " + err);
    }
}

void PostgresStorage::execSimple(const char* sql) {
    PgResultPtr res(PQexec(conn_, sql));
    ExecStatusType status = PQresultStatus(res.get());
    if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK) {
        throw std::runtime_error(std::string("Ошибка SQL: ") + PQerrorMessage(conn_));
    }
}

void PostgresStorage::ensureSchema() {
    const char* createContactsSql =
        "CREATE TABLE IF NOT EXISTS contacts ("
        "id SERIAL PRIMARY KEY,"
        "first_name TEXT NOT NULL,"
        "last_name TEXT NOT NULL,"
        "middle_name TEXT NOT NULL DEFAULT '',"
        "address TEXT NOT NULL DEFAULT '',"
        "birth_date DATE,"
        "email TEXT NOT NULL"
        ");";

    const char* createPhonesSql =
        "CREATE TABLE IF NOT EXISTS contact_phones ("
        "id SERIAL PRIMARY KEY,"
        "contact_id INTEGER NOT NULL REFERENCES contacts(id) ON DELETE CASCADE,"
        "phone_type TEXT NOT NULL,"
        "phone_number TEXT NOT NULL"
        ");";

    execSimple(createContactsSql);
    execSimple(createPhonesSql);
}

std::string PostgresStorage::description() const {
    if (conn_ != nullptr && PQdb(conn_) != nullptr) {
        return std::string("PostgreSQL (БД: ") + PQdb(conn_) + ")";
    }
    return "PostgreSQL";
}

std::vector<Contact> PostgresStorage::loadAll() {
    ensureConnected();

    std::vector<Contact> contacts;
    std::unordered_map<int, std::size_t> idToIndex;

    PgResultPtr contactsRes(PQexec(
        conn_,
        "SELECT id, first_name, last_name, middle_name, address, "
        "COALESCE(TO_CHAR(birth_date, 'YYYY-MM-DD'), ''), email "
        "FROM contacts ORDER BY id;"
    ));
    if (PQresultStatus(contactsRes.get()) != PGRES_TUPLES_OK) {
        throw std::runtime_error(std::string("Ошибка чтения contacts: ") + PQerrorMessage(conn_));
    }

    int rows = PQntuples(contactsRes.get());
    contacts.reserve(static_cast<std::size_t>(rows));
    for (int i = 0; i < rows; ++i) {
        Contact c;
        int id = std::stoi(PQgetvalue(contactsRes.get(), i, 0));
        c.setId(id);
        c.setFirstName(PQgetvalue(contactsRes.get(), i, 1));
        c.setLastName(PQgetvalue(contactsRes.get(), i, 2));
        c.setMiddleName(PQgetvalue(contactsRes.get(), i, 3));
        c.setAddress(PQgetvalue(contactsRes.get(), i, 4));
        std::string dateStr = PQgetvalue(contactsRes.get(), i, 5);
        if (!dateStr.empty()) {
            Date parsed;
            if (Date::fromIsoString(dateStr, parsed)) {
                c.setBirthDate(parsed);
            }
        }
        c.setEmail(PQgetvalue(contactsRes.get(), i, 6));
        idToIndex[id] = contacts.size();
        contacts.push_back(std::move(c));
    }

    PgResultPtr phonesRes(PQexec(
        conn_,
        "SELECT contact_id, phone_type, phone_number FROM contact_phones ORDER BY id;"
    ));
    if (PQresultStatus(phonesRes.get()) != PGRES_TUPLES_OK) {
        throw std::runtime_error(std::string("Ошибка чтения contact_phones: ") + PQerrorMessage(conn_));
    }

    int phoneRows = PQntuples(phonesRes.get());
    for (int i = 0; i < phoneRows; ++i) {
        int contactId = std::stoi(PQgetvalue(phonesRes.get(), i, 0));
        auto it = idToIndex.find(contactId);
        if (it == idToIndex.end()) {
            continue;
        }
        PhoneType type = PhoneType::Work;
        if (phoneTypeFromCode(PQgetvalue(phonesRes.get(), i, 1), type)) {
            contacts[it->second].addPhone(PhoneNumber{type, PQgetvalue(phonesRes.get(), i, 2)});
        }
    }

    return contacts;
}

int PostgresStorage::add(Contact& contact) {
    ensureConnected();
    execSimple("BEGIN;");
    try {
        std::string birthIso = contact.birthDate().isEmpty() ? "" : contact.birthDate().toIsoString();
        const char* paramValues[6] = {
            contact.firstName().c_str(),
            contact.lastName().c_str(),
            contact.middleName().c_str(),
            contact.address().c_str(),
            birthIso.empty() ? nullptr : birthIso.c_str(),
            contact.email().c_str()
        };

        PgResultPtr res(PQexecParams(
            conn_,
            "INSERT INTO contacts (first_name, last_name, middle_name, address, birth_date, email) "
            "VALUES ($1, $2, $3, $4, $5, $6) RETURNING id;",
            6, nullptr, paramValues, nullptr, nullptr, 0
        ));
        if (PQresultStatus(res.get()) != PGRES_TUPLES_OK || PQntuples(res.get()) != 1) {
            throw std::runtime_error(std::string("Ошибка добавления контакта: ") + PQerrorMessage(conn_));
        }

        int newId = std::stoi(PQgetvalue(res.get(), 0, 0));
        std::string idStr = std::to_string(newId);

        for (const auto& phone : contact.phones()) {
            std::string typeCode = phoneTypeToCode(phone.type);
            const char* phoneParams[3] = {
                idStr.c_str(),
                typeCode.c_str(),
                phone.number.c_str()
            };
            PgResultPtr pRes(PQexecParams(
                conn_,
                "INSERT INTO contact_phones (contact_id, phone_type, phone_number) VALUES ($1, $2, $3);",
                3, nullptr, phoneParams, nullptr, nullptr, 0
            ));
            if (PQresultStatus(pRes.get()) != PGRES_COMMAND_OK) {
                throw std::runtime_error(std::string("Ошибка добавления телефона: ") + PQerrorMessage(conn_));
            }
        }

        execSimple("COMMIT;");
        contact.setId(newId);
        return newId;
    } catch (...) {
        PQexec(conn_, "ROLLBACK;");
        throw;
    }
}

bool PostgresStorage::update(const Contact& contact) {
    ensureConnected();
    execSimple("BEGIN;");
    try {
        std::string idStr = std::to_string(contact.id());
        std::string birthIso = contact.birthDate().isEmpty() ? "" : contact.birthDate().toIsoString();
        const char* paramValues[7] = {
            contact.firstName().c_str(),
            contact.lastName().c_str(),
            contact.middleName().c_str(),
            contact.address().c_str(),
            birthIso.empty() ? nullptr : birthIso.c_str(),
            contact.email().c_str(),
            idStr.c_str()
        };

        PgResultPtr res(PQexecParams(
            conn_,
            "UPDATE contacts SET first_name = $1, last_name = $2, middle_name = $3, "
            "address = $4, birth_date = $5, email = $6 WHERE id = $7;",
            7, nullptr, paramValues, nullptr, nullptr, 0
        ));
        if (PQresultStatus(res.get()) != PGRES_COMMAND_OK) {
            throw std::runtime_error(std::string("Ошибка обновления контакта: ") + PQerrorMessage(conn_));
        }
        int affected = std::stoi(PQcmdTuples(res.get()));
        if (affected == 0) {
            execSimple("ROLLBACK;");
            return false;
        }

        const char* idParam[1] = {idStr.c_str()};
        PgResultPtr delRes(PQexecParams(
            conn_,
            "DELETE FROM contact_phones WHERE contact_id = $1;",
            1, nullptr, idParam, nullptr, nullptr, 0
        ));
        if (PQresultStatus(delRes.get()) != PGRES_COMMAND_OK) {
            throw std::runtime_error(std::string("Ошибка очистки телефонов: ") + PQerrorMessage(conn_));
        }

        for (const auto& phone : contact.phones()) {
            std::string typeCode = phoneTypeToCode(phone.type);
            const char* phoneParams[3] = {
                idStr.c_str(),
                typeCode.c_str(),
                phone.number.c_str()
            };
            PgResultPtr pRes(PQexecParams(
                conn_,
                "INSERT INTO contact_phones (contact_id, phone_type, phone_number) VALUES ($1, $2, $3);",
                3, nullptr, phoneParams, nullptr, nullptr, 0
            ));
            if (PQresultStatus(pRes.get()) != PGRES_COMMAND_OK) {
                throw std::runtime_error(std::string("Ошибка обновления телефона: ") + PQerrorMessage(conn_));
            }
        }

        execSimple("COMMIT;");
        return true;
    } catch (...) {
        PQexec(conn_, "ROLLBACK;");
        throw;
    }
}

bool PostgresStorage::remove(int id) {
    ensureConnected();
    std::string idStr = std::to_string(id);
    const char* params[1] = {idStr.c_str()};
    PgResultPtr res(PQexecParams(
        conn_,
        "DELETE FROM contacts WHERE id = $1;",
        1, nullptr, params, nullptr, nullptr, 0
    ));
    if (PQresultStatus(res.get()) != PGRES_COMMAND_OK) {
        throw std::runtime_error(std::string("Ошибка удаления контакта: ") + PQerrorMessage(conn_));
    }
    return std::stoi(PQcmdTuples(res.get())) > 0;
}
