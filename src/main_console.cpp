#include "core/PhoneBook.h"
#include "storage/FileStorage.h"
#include "ui/ConsoleUI.h"

#include <iostream>
#include <memory>
#include <string>

int main(int argc, char* argv[]) {
    std::string filePath = "data/contacts.txt";
    if (argc > 1) {
        filePath = argv[1];
    }

    try {
        auto storage = std::make_unique<FileStorage>(filePath);
        PhoneBook phoneBook(std::move(storage));
        ConsoleUI ui(phoneBook);
        ui.run();
    } catch (const std::exception& ex) {
        std::cerr << "Критическая ошибка: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
