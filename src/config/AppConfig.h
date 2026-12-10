#ifndef PHONEBOOK_CONFIG_APPCONFIG_H
#define PHONEBOOK_CONFIG_APPCONFIG_H

#include <string>

enum class StorageType {
    File,
    Postgres
};

struct AppConfig {
    StorageType storageType = StorageType::File;
    std::string filePath = "data/contacts.txt";
    std::string pgConnInfo = "host=localhost port=5432 dbname=phonebook user=postgres";
};

AppConfig loadAppConfig(const std::string& defaultConfigPath, int argc, char* argv[]);

#endif // PHONEBOOK_CONFIG_APPCONFIG_H
