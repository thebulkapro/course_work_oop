#include "config/AppConfig.h"
#include "core/PhoneBook.h"
#include "storage/PostgresStorage.h"

#include <cassert>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

int main(int argc, char* argv[]) {
    std::string connInfo;
    if (argc > 1) {
        connInfo = argv[1];
    } else if (const char* envConn = std::getenv("PHONEBOOK_TEST_PG_CONNINFO")) {
        connInfo = envConn;
    } else {
        std::cout << "[SKIP] PostgreSQL integration test skipped (pass conninfo or set PHONEBOOK_TEST_PG_CONNINFO).\n";
        return 0;
    }

    {
        PhoneBook book(std::make_unique<PostgresStorage>(connInfo));

        // Clean any leftover test data first
        for (const auto& existing : book.getAll()) {
            book.removeContact(existing.id());
        }

        Contact c1;
        c1.setFirstName("  Дмитрий  ");
        c1.setLastName("  Кузнецов  ");
        c1.setMiddleName("Александрович");
        c1.setAddress("Санкт-Петербург, пр. Науки, 10");
        c1.setBirthDate(Date(29, 2, 2004));
        c1.setEmail("  dmitry04 @ spbstu.ru  ");
        c1.addPhone(PhoneNumber{PhoneType::Work, "+7(812)123-45-67"});
        c1.addPhone(PhoneNumber{PhoneType::Service, "8(812)7654321"});

        std::string err;
        assert(book.addContact(c1, err));
        assert(c1.id() > 0);
        assert(c1.email() == "dmitry04@spbstu.ru");

        Contact c2;
        c2.setFirstName("Елена");
        c2.setLastName("Волкова");
        c2.setEmail("elena@mail.ru");
        c2.addPhone(PhoneNumber{PhoneType::Home, "+78121112233"});
        assert(book.addContact(c2, err));
        assert(c2.id() > c1.id());

        // Update c2 (including changing phone list and adding birth date)
        c2.setMiddleName("Игоревна");
        c2.setBirthDate(Date(10, 11, 2003));
        c2.addPhone(PhoneNumber{PhoneType::Work, "88129998877"});
        assert(book.updateContact(c2, err));
    }

    // Reload in a new PostgresStorage instance and verify full persistence
    {
        PhoneBook reloaded(std::make_unique<PostgresStorage>(connInfo));
        assert(reloaded.getAll().size() == 2);

        SearchFilter filter;
        filter.lastName = "волк";
        filter.phone = "9998877";
        auto found = reloaded.search(filter);
        assert(found.size() == 1);
        assert(found[0].middleName() == "Игоревна");
        assert(found[0].birthDate() == Date(10, 11, 2003));
        assert(found[0].phones().size() == 2);

        auto sorted = reloaded.sortBy(SortField::LastName, true);
        assert(sorted[0].lastName() == "Волкова");
        assert(sorted[1].lastName() == "Кузнецов");

        assert(reloaded.removeContact(sorted[0].id()));
        assert(reloaded.removeContact(sorted[1].id()));
        assert(reloaded.getAll().empty());
    }

    std::cout << "[PASS] PostgreSQL integration test passed!\n";
    return 0;
}
