#include "config/AppConfig.h"
#include "core/PhoneBook.h"
#include "storage/FileStorage.h"
#include "storage/PostgresStorage.h"
#include "ui/ConsoleUI.h"

#include <iostream>
#include <memory>

int main(int argc, char* argv[]) {
    try {
        AppConfig config = loadAppConfig("config.txt", argc, argv);
        // Support simple positional path argument as in Task 1 (when not starting with "--")
        if (argc > 1 && std::string(argv[1]).rfind("--", 0) != 0) {
            config.storageType = StorageType::File;
            config.filePath = argv[1];
        }

        std::unique_ptr<IContactStorage> storage;
        if (config.storageType == StorageType::Postgres) {
            storage = std::make_unique<PostgresStorage>(config.pgConnInfo);
        } else {
            storage = std::make_unique<FileStorage>(config.filePath);
        }

        PhoneBook phoneBook(std::move(storage));
        ConsoleUI ui(phoneBook);
        ui.run();
    } catch (const std::exception& ex) {
        std::cerr << "Критическая ошибка: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
