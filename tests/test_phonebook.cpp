#include "core/PhoneBook.h"
#include "model/Date.h"
#include "storage/FileStorage.h"
#include "validation/Validator.h"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

namespace {

void testNameValidation() {
    assert(Validator::isValidName("Иван"));
    assert(Validator::isValidName("  Анна-Мария  "));
    assert(Validator::isValidName("Иван 2"));
    assert(Validator::isValidName("Я"));
    assert(Validator::isValidName("John-Doe 3"));
    assert(Validator::isValidName("Ёлкин-Палкин"));
    assert(Validator::normalizeName("   Петров   ") == "Петров");

    assert(!Validator::isValidName(""));
    assert(!Validator::isValidName("   "));
    assert(!Validator::isValidName("-Иван"));
    assert(!Validator::isValidName("Иван-"));
    assert(!Validator::isValidName("  Иван-  "));
    assert(!Validator::isValidName("1Иван"));
    assert(!Validator::isValidName("Иван!"));
    assert(!Validator::isValidName("Иван_Петров"));

    std::cout << "[PASS] testNameValidation\n";
}

void testPhoneValidation() {
    assert(Validator::isValidPhone("+78121234567"));
    assert(Validator::isValidPhone("88121234567"));
    assert(Validator::isValidPhone("+7(812)1234567"));
    assert(Validator::isValidPhone("8(812)1234567"));
    assert(Validator::isValidPhone("+7(812)123-45-67"));
    assert(Validator::isValidPhone("8(812)123-45-67"));
    assert(Validator::isValidPhone("  +7(812)123-45-67  "));

    assert(!Validator::isValidPhone(""));
    assert(!Validator::isValidPhone("78121234567"));
    assert(!Validator::isValidPhone("+88121234567"));
    assert(!Validator::isValidPhone("+7812123456"));
    assert(!Validator::isValidPhone("+781212345678"));
    assert(!Validator::isValidPhone("+7(812)123-4567"));
    assert(!Validator::isValidPhone("+7 812 123 45 67"));
    assert(!Validator::isValidPhone("8(81)123-45-67"));

    std::cout << "[PASS] testPhoneValidation\n";
}

void testDateValidation() {
    assert(Date::isLeapYear(2000));
    assert(Date::isLeapYear(2024));
    assert(!Date::isLeapYear(1900));
    assert(!Date::isLeapYear(2023));

    Date d;
    assert(Validator::parseAndValidateBirthDate("29.02.2000", d));
    assert(d == Date(29, 2, 2000));
    assert(Validator::parseAndValidateBirthDate("29.02.2024", d));
    assert(Validator::parseAndValidateBirthDate("", d));
    assert(d.isEmpty());

    // Invalid calendar dates
    assert(!Validator::parseAndValidateBirthDate("29.02.1900", d));
    assert(!Validator::parseAndValidateBirthDate("29.02.2023", d));
    assert(!Validator::parseAndValidateBirthDate("31.04.2000", d));
    assert(!Validator::parseAndValidateBirthDate("00.05.2000", d));
    assert(!Validator::parseAndValidateBirthDate("15.13.2000", d));
    assert(!Validator::parseAndValidateBirthDate("2000-05-15", d));

    // Today and future dates must fail (< today)
    Date today = Date::today();
    assert(!Validator::isValidBirthDate(today));
    Date future(today.day(), today.month(), today.year() + 1);
    assert(!Validator::isValidBirthDate(future));

    std::cout << "[PASS] testDateValidation\n";
}

void testEmailValidation() {
    assert(Validator::normalizeEmail("  ivan123  @  mail.ru  ") == "ivan123@mail.ru");
    assert(Validator::isValidEmail("  ivan123  @  mail.ru  "));
    assert(Validator::isValidEmail("user1@domain2"));
    assert(Validator::isValidEmail("student2026 @ edu.spbstu.ru"));

    assert(!Validator::isValidEmail(""));
    assert(!Validator::isValidEmail("иван@mail.ru"));
    assert(!Validator::isValidEmail("ivan@почта.рф"));
    assert(!Validator::isValidEmail("user name@mail.ru"));
    assert(!Validator::isValidEmail("user@@mail.ru"));
    assert(!Validator::isValidEmail("user@.ru"));
    assert(!Validator::isValidEmail("user@mail."));
    assert(!Validator::isValidEmail("@mail.ru"));
    assert(!Validator::isValidEmail("user@"));

    std::cout << "[PASS] testEmailValidation\n";
}

void testFileStorageAndPhoneBook() {
    const std::string testFile = "/tmp/phonebook_unit_test_contacts.txt";
    std::filesystem::remove(testFile);

    {
        PhoneBook book(std::make_unique<FileStorage>(testFile));

        // Missing required phone -> rejected
        Contact invalid;
        invalid.setFirstName("Иван");
        invalid.setLastName("Иванов");
        invalid.setEmail("ivan@mail.ru");
        std::string err;
        assert(!book.addContact(invalid, err));

        // Valid contact #1 with multiple phones & spaces to normalize
        Contact c1;
        c1.setFirstName("  Борис  ");
        c1.setLastName("  Смирнов  ");
        c1.setMiddleName("  Олегович  ");
        c1.setAddress("  Санкт-Петербург, Политехническая 29  ");
        c1.setBirthDate(Date(12, 3, 2004));
        c1.setEmail("  boris12 @ spbstu.ru  ");
        c1.addPhone(PhoneNumber{PhoneType::Work, "+7(812)123-45-67"});
        c1.addPhone(PhoneNumber{PhoneType::Home, "88121234567"});
        c1.addPhone(PhoneNumber{PhoneType::Service, "+78127654321"});
        assert(book.addContact(c1, err));
        assert(c1.id() == 1);
        assert(c1.firstName() == "Борис");
        assert(c1.email() == "boris12@spbstu.ru");

        // Valid contact #2 with only required fields
        Contact c2;
        c2.setFirstName("Анна");
        c2.setLastName("Алексеева");
        c2.setEmail("anna@gmail.com");
        c2.addPhone(PhoneNumber{PhoneType::Work, "8(812)1234567"});
        assert(book.addContact(c2, err));
        assert(c2.id() == 2);

        // Sorting
        auto sortedLast = book.sortBy(SortField::LastName, true);
        assert(sortedLast.size() == 2);
        assert(sortedLast[0].lastName() == "Алексеева");
        assert(sortedLast[1].lastName() == "Смирнов");

        auto sortedLastDesc = book.sortBy(SortField::LastName, false);
        assert(sortedLastDesc[0].lastName() == "Смирнов");

        // Multi-field search (case-insensitive Cyrillic + phone substring)
        SearchFilter filter;
        filter.lastName = "смирн";
        filter.phone = "7654321";
        auto found = book.search(filter);
        assert(found.size() == 1);
        assert(found[0].id() == 1);

        // Search mismatch on second criterion
        filter.email = "gmail";
        assert(book.search(filter).empty());

        // Edit contact #2
        c2.setMiddleName("Петровна");
        c2.setBirthDate(Date(1, 1, 2005));
        assert(book.updateContact(c2, err));
    }

    // Reload from disk in a fresh PhoneBook instance
    {
        PhoneBook reloaded(std::make_unique<FileStorage>(testFile));
        assert(reloaded.getAll().size() == 2);
        const Contact* c1 = reloaded.findById(1);
        assert(c1 != nullptr);
        assert(c1->phones().size() == 3);
        assert(c1->phones()[2].type == PhoneType::Service);

        const Contact* c2 = reloaded.findById(2);
        assert(c2 != nullptr);
        assert(c2->middleName() == "Петровна");
        assert(c2->birthDate() == Date(1, 1, 2005));

        assert(reloaded.removeContact(1));
        assert(!reloaded.removeContact(999));
        assert(reloaded.getAll().size() == 1);
    }

    // Confirm deletion persisted
    {
        PhoneBook afterDelete(std::make_unique<FileStorage>(testFile));
        assert(afterDelete.getAll().size() == 1);
        assert(afterDelete.findById(2) != nullptr);
    }

    std::filesystem::remove(testFile);
    std::cout << "[PASS] testFileStorageAndPhoneBook\n";
}

} // namespace

int main() {
    testNameValidation();
    testPhoneValidation();
    testDateValidation();
    testEmailValidation();
    testFileStorageAndPhoneBook();
    std::cout << "All Task 1 tests passed!\n";
    return 0;
}
