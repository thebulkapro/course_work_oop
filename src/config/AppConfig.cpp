#include "config/AppConfig.h"

#include "validation/Validator.h"

#include <fstream>
#include <stdexcept>

namespace {

StorageType parseStorageType(const std::string& raw) {
    std::string value = Validator::toLowerUtf8(Validator::trim(raw));
    if (value == "file") {
        return StorageType::File;
    }
    if (value == "postgres" || value == "postgresql" || value == "db") {
        return StorageType::Postgres;
    }
    throw std::invalid_argument("Неизвестный тип хранилища: " + raw + " (ожидается file или postgres)");
}

void applyConfigFile(const std::string& path, AppConfig& config) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return; // Use defaults if config file does not exist
    }
    std::string line;
    while (std::getline(in, line)) {
        std::string trimmed = Validator::trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }
        std::size_t sep = trimmed.find('=');
        if (sep == std::string::npos) {
            continue;
        }
        std::string key = Validator::toLowerUtf8(Validator::trim(trimmed.substr(0, sep)));
        std::string val = Validator::trim(trimmed.substr(sep + 1));

        if (key == "storage") {
            config.storageType = parseStorageType(val);
        } else if (key == "file_path") {
            config.filePath = val;
        } else if (key == "pg_conninfo") {
            config.pgConnInfo = val;
        }
    }
}

} // namespace

AppConfig loadAppConfig(const std::string& defaultConfigPath, int argc, char* argv[]) {
    AppConfig config;
#ifdef PHONEBOOK_DEFAULT_STORAGE_POSTGRES
    config.storageType = StorageType::Postgres;
#endif

    std::string configPath = defaultConfigPath;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        const std::string prefix = "--config=";
        if (arg.rfind(prefix, 0) == 0) {
            configPath = arg.substr(prefix.size());
        }
    }

    applyConfigFile(configPath, config);

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.rfind("--storage=", 0) == 0) {
            config.storageType = parseStorageType(arg.substr(10));
        } else if (arg.rfind("--file=", 0) == 0) {
            config.filePath = arg.substr(7);
        } else if (arg.rfind("--pg=", 0) == 0) {
            config.pgConnInfo = arg.substr(5);
        }
    }

    return config;
}
