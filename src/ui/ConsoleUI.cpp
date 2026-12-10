#include "ui/ConsoleUI.h"

#include "validation/Validator.h"

#include <iostream>
#include <limits>

ConsoleUI::ConsoleUI(PhoneBook& phoneBook) : phoneBook_(phoneBook) {}

void ConsoleUI::run() {
    std::cout << "=== Телефонный справочник ===\n";
    std::cout << "Хранилище: " << phoneBook_.storageDescription() << "\n";

    while (true) {
        printMenu();
        std::string choice = Validator::trim(readLine("Выберите действие: "));
        if (std::cin.eof()) {
            break;
        }
        if (choice == "1") {
            printContacts(phoneBook_.getAll());
        } else if (choice == "2") {
            handleAdd();
        } else if (choice == "3") {
            handleEdit();
        } else if (choice == "4") {
            handleDelete();
        } else if (choice == "5") {
            handleSort();
        } else if (choice == "6") {
            handleSearch();
        } else if (choice == "0") {
            std::cout << "Выход из программы.\n";
            break;
        } else {
            std::cout << "Неизвестный пункт меню.\n";
        }
    }
}

void ConsoleUI::printMenu() const {
    std::cout << "\n--- Меню ---\n"
              << "1. Показать все контакты\n"
              << "2. Добавить контакт\n"
              << "3. Редактировать контакт\n"
              << "4. Удалить контакт\n"
              << "5. Сортировать контакты\n"
              << "6. Поиск по нескольким полям\n"
              << "0. Выход\n";
}

void ConsoleUI::printContacts(const std::vector<Contact>& contacts) const {
    if (contacts.empty()) {
        std::cout << "Список контактов пуст.\n";
        return;
    }
    std::cout << "\nВсего контактов: " << contacts.size() << "\n";
    std::cout << "------------------------------------------------------------\n";
    for (const auto& c : contacts) {
        std::cout << "ID: " << c.id() << "\n"
                  << "  ФИО:           " << c.lastName() << " " << c.firstName();
        if (!c.middleName().empty()) {
            std::cout << " " << c.middleName();
        }
        std::cout << "\n";
        if (!c.address().empty()) {
            std::cout << "  Адрес:         " << c.address() << "\n";
        }
        if (!c.birthDate().isEmpty()) {
            std::cout << "  Дата рождения: " << c.birthDate().toString() << "\n";
        }
        std::cout << "  Email:         " << c.email() << "\n"
                  << "  Телефоны:      " << c.phonesAsString() << "\n"
                  << "------------------------------------------------------------\n";
    }
}

std::string ConsoleUI::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

PhoneType ConsoleUI::readPhoneType() const {
    while (true) {
        std::string choice = Validator::trim(
            readLine("  Тип номера (1 - Рабочий, 2 - Домашний, 3 - Служебный): ")
        );
        if (choice == "1") return PhoneType::Work;
        if (choice == "2") return PhoneType::Home;
        if (choice == "3") return PhoneType::Service;
        std::cout << "  Введите 1, 2 или 3.\n";
    }
}

std::vector<PhoneNumber> ConsoleUI::readPhones(const std::vector<PhoneNumber>* existing) const {
    std::vector<PhoneNumber> phones;
    if (existing != nullptr) {
        phones = *existing;
    }

    while (true) {
        if (!phones.empty()) {
            std::cout << "Текущие номера:\n";
            for (std::size_t i = 0; i < phones.size(); ++i) {
                std::cout << "  [" << (i + 1) << "] " << phoneTypeToRussian(phones[i].type)
                          << ": " << phones[i].number << "\n";
            }
        }
        std::string action = Validator::trim(
            readLine("Телефоны (a - добавить, d - удалить, Enter - закончить): ")
        );
        if (action.empty()) {
            if (phones.empty()) {
                std::cout << "Нужно добавить хотя бы один номер.\n";
                continue;
            }
            break;
        }
        if (action == "a" || action == "A") {
            PhoneType type = readPhoneType();
            std::string number = readLine("  Номер (например +7(812)123-45-67): ");
            if (!Validator::isValidPhone(number)) {
                std::cout << "  Некорректный формат телефона!\n";
                continue;
            }
            phones.push_back(PhoneNumber{type, Validator::normalizePhone(number)});
        } else if (action == "d" || action == "D") {
            if (phones.size() <= 1) {
                std::cout << "Нельзя удалить последний номер.\n";
                continue;
            }
            std::string idxStr = Validator::trim(readLine("  Номер в списке для удаления: "));
            try {
                std::size_t idx = std::stoul(idxStr);
                if (idx >= 1 && idx <= phones.size()) {
                    phones.erase(phones.begin() + static_cast<std::ptrdiff_t>(idx - 1));
                } else {
                    std::cout << "  Неверный индекс.\n";
                }
            } catch (...) {
                std::cout << "  Введите число.\n";
            }
        }
    }
    return phones;
}

void ConsoleUI::handleAdd() {
    Contact contact;
    std::cout << "\n--- Добавление контакта ---\n";

    while (true) {
        std::string lastName = readLine("Фамилия*: ");
        if (Validator::isValidName(lastName)) {
            contact.setLastName(Validator::normalizeName(lastName));
            break;
        }
        std::cout << "Ошибка: некорректная фамилия.\n";
    }

    while (true) {
        std::string firstName = readLine("Имя*: ");
        if (Validator::isValidName(firstName)) {
            contact.setFirstName(Validator::normalizeName(firstName));
            break;
        }
        std::cout << "Ошибка: некорректное имя.\n";
    }

    while (true) {
        std::string middleName = Validator::trim(readLine("Отчество (Enter — пропустить): "));
        if (middleName.empty() || Validator::isValidName(middleName)) {
            contact.setMiddleName(middleName);
            break;
        }
        std::cout << "Ошибка: некорректное отчество.\n";
    }

    contact.setAddress(Validator::trim(readLine("Адрес (Enter — пропустить): ")));

    while (true) {
        std::string dateStr = readLine("Дата рождения ДД.ММ.ГГГГ (Enter — пропустить): ");
        Date date;
        if (Validator::parseAndValidateBirthDate(dateStr, date)) {
            contact.setBirthDate(date);
            break;
        }
        std::cout << "Ошибка: дата должна быть корректной (ДД.ММ.ГГГГ) и меньше текущей.\n";
    }

    while (true) {
        std::string email = readLine("Email*: ");
        if (Validator::isValidEmail(email)) {
            contact.setEmail(Validator::normalizeEmail(email));
            break;
        }
        std::cout << "Ошибка: некорректный email.\n";
    }

    contact.setPhones(readPhones());

    std::string error;
    if (phoneBook_.addContact(contact, error)) {
        std::cout << "Контакт успешно добавлен (ID=" << contact.id() << ").\n";
    } else {
        std::cout << "Не удалось добавить контакт: " << error << "\n";
    }
}

void ConsoleUI::handleEdit() {
    std::string idStr = Validator::trim(readLine("Введите ID контакта для редактирования: "));
    int id = 0;
    try {
        id = std::stoi(idStr);
    } catch (...) {
        std::cout << "Некорректный ID.\n";
        return;
    }

    const Contact* existing = phoneBook_.findById(id);
    if (!existing) {
        std::cout << "Контакт с ID " << id << " не найден.\n";
        return;
    }

    Contact updated = *existing;
    std::cout << "Нажмите Enter, чтобы оставить текущее значение. Для очистки необязательного поля введите '-'.\n";

    std::string input = readLine("Фамилия [" + updated.lastName() + "]: ");
    if (!Validator::trim(input).empty()) {
        updated.setLastName(input);
    }

    input = readLine("Имя [" + updated.firstName() + "]: ");
    if (!Validator::trim(input).empty()) {
        updated.setFirstName(input);
    }

    input = readLine("Отчество [" + updated.middleName() + "]: ");
    if (Validator::trim(input) == "-") {
        updated.setMiddleName("");
    } else if (!Validator::trim(input).empty()) {
        updated.setMiddleName(input);
    }

    input = readLine("Адрес [" + updated.address() + "]: ");
    if (Validator::trim(input) == "-") {
        updated.setAddress("");
    } else if (!Validator::trim(input).empty()) {
        updated.setAddress(input);
    }

    input = readLine("Дата рождения [" + updated.birthDate().toString() + "]: ");
    if (Validator::trim(input) == "-") {
        updated.setBirthDate(Date());
    } else if (!Validator::trim(input).empty()) {
        Date newDate;
        if (!Validator::parseAndValidateBirthDate(input, newDate)) {
            std::cout << "Некорректная дата рождения. Изменения отменены.\n";
            return;
        }
        updated.setBirthDate(newDate);
    }

    input = readLine("Email [" + updated.email() + "]: ");
    if (!Validator::trim(input).empty()) {
        updated.setEmail(input);
    }

    std::string editPhones = Validator::trim(readLine("Редактировать телефоны? (y/n): "));
    if (editPhones == "y" || editPhones == "Y") {
        updated.setPhones(readPhones(&updated.phones()));
    }

    std::string error;
    if (phoneBook_.updateContact(updated, error)) {
        std::cout << "Контакт обновлён.\n";
    } else {
        std::cout << "Ошибка обновления: " << error << "\n";
    }
}

void ConsoleUI::handleDelete() {
    std::string idStr = Validator::trim(readLine("Введите ID контакта для удаления: "));
    int id = 0;
    try {
        id = std::stoi(idStr);
    } catch (...) {
        std::cout << "Некорректный ID.\n";
        return;
    }

    if (phoneBook_.removeContact(id)) {
        std::cout << "Контакт удалён.\n";
    } else {
        std::cout << "Контакт с ID " << id << " не найден.\n";
    }
}

void ConsoleUI::handleSort() {
    std::cout << "Поле сортировки:\n"
              << "1. Фамилия\n"
              << "2. Имя\n"
              << "3. Отчество\n"
              << "4. Дата рождения\n"
              << "5. Email\n"
              << "6. Адрес\n";
    std::string fieldChoice = Validator::trim(readLine("Выбор поля: "));
    SortField field = SortField::LastName;
    if (fieldChoice == "1") field = SortField::LastName;
    else if (fieldChoice == "2") field = SortField::FirstName;
    else if (fieldChoice == "3") field = SortField::MiddleName;
    else if (fieldChoice == "4") field = SortField::BirthDate;
    else if (fieldChoice == "5") field = SortField::Email;
    else if (fieldChoice == "6") field = SortField::Address;
    else {
        std::cout << "Неверный выбор поля.\n";
        return;
    }

    std::string orderChoice = Validator::trim(readLine("Порядок (1 - по возрастанию, 2 - по убыванию): "));
    bool ascending = (orderChoice != "2");
    printContacts(phoneBook_.sortBy(field, ascending));
}

void ConsoleUI::handleSearch() {
    std::cout << "\n--- Поиск по нескольким полям (Enter — не учитывать поле) ---\n";
    SearchFilter filter;
    filter.lastName = readLine("Фамилия содержит: ");
    filter.firstName = readLine("Имя содержит: ");
    filter.middleName = readLine("Отчество содержит: ");
    filter.address = readLine("Адрес содержит: ");
    filter.birthDate = readLine("Дата рождения содержит: ");
    filter.email = readLine("Email содержит: ");
    filter.phone = readLine("Телефон содержит: ");

    printContacts(phoneBook_.search(filter));
}
