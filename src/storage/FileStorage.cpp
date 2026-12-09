#include "storage/FileStorage.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

FileStorage::FileStorage(std::string filePath)
    : filePath_(std::move(filePath)) {}

std::string FileStorage::description() const {
    return "Файл (" + filePath_ + ")";
}

std::string FileStorage::escapeValue(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (char ch : value) {
        if (ch == '\\') {
            out += "\\\\";
        } else if (ch == '\n') {
            out += "\\n";
        } else if (ch == '\r') {
            // skip CR
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

std::string FileStorage::unescapeValue(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '\\' && i + 1 < value.size()) {
            if (value[i + 1] == 'n') {
                out.push_back('\n');
                ++i;
                continue;
            }
            if (value[i + 1] == '\\') {
                out.push_back('\\');
                ++i;
                continue;
            }
        }
        out.push_back(value[i]);
    }
    return out;
}

std::vector<Contact> FileStorage::loadAll() {
    std::vector<Contact> contacts;
    std::ifstream in(filePath_);
    if (!in.is_open()) {
        return contacts; // File does not exist yet
    }

    std::string line;
    bool insideBlock = false;
    Contact current;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line == "BEGIN_CONTACT") {
            insideBlock = true;
            current = Contact();
            continue;
        }
        if (line == "END_CONTACT") {
            if (insideBlock) {
                contacts.push_back(current);
                insideBlock = false;
            }
            continue;
        }
        if (!insideBlock) {
            continue;
        }

        std::size_t sep = line.find('=');
        if (sep == std::string::npos) {
            continue;
        }
        std::string key = line.substr(0, sep);
        std::string val = unescapeValue(line.substr(sep + 1));

        if (key == "ID") {
            try {
                current.setId(std::stoi(val));
            } catch (...) {
                current.setId(0);
            }
        } else if (key == "FIRST_NAME") {
            current.setFirstName(val);
        } else if (key == "LAST_NAME") {
            current.setLastName(val);
        } else if (key == "MIDDLE_NAME") {
            current.setMiddleName(val);
        } else if (key == "ADDRESS") {
            current.setAddress(val);
        } else if (key == "BIRTH_DATE") {
            Date date;
            if (!val.empty() && Date::fromString(val, date)) {
                current.setBirthDate(date);
            }
        } else if (key == "EMAIL") {
            current.setEmail(val);
        } else if (key == "PHONE") {
            std::size_t pipePos = val.find('|');
            if (pipePos != std::string::npos) {
                PhoneType type = PhoneType::Work;
                if (phoneTypeFromCode(val.substr(0, pipePos), type)) {
                    current.addPhone(PhoneNumber{type, val.substr(pipePos + 1)});
                }
            }
        }
    }

    return contacts;
}

bool FileStorage::saveAll(const std::vector<Contact>& contacts) const {
    std::filesystem::path path(filePath_);
    if (path.has_parent_path() && !path.parent_path().empty()) {
        std::filesystem::create_directories(path.parent_path());
    }

    std::ofstream out(filePath_, std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("Не удалось открыть файл для записи: " + filePath_);
    }

    for (const auto& c : contacts) {
        out << "BEGIN_CONTACT\n";
        out << "ID=" << c.id() << "\n";
        out << "FIRST_NAME=" << escapeValue(c.firstName()) << "\n";
        out << "LAST_NAME=" << escapeValue(c.lastName()) << "\n";
        out << "MIDDLE_NAME=" << escapeValue(c.middleName()) << "\n";
        out << "ADDRESS=" << escapeValue(c.address()) << "\n";
        out << "BIRTH_DATE=" << c.birthDate().toString() << "\n";
        out << "EMAIL=" << escapeValue(c.email()) << "\n";
        for (const auto& phone : c.phones()) {
            out << "PHONE=" << phoneTypeToCode(phone.type) << "|" << escapeValue(phone.number) << "\n";
        }
        out << "END_CONTACT\n";
    }

    return out.good();
}

int FileStorage::add(Contact& contact) {
    auto contacts = loadAll();
    int maxId = 0;
    for (const auto& c : contacts) {
        if (c.id() > maxId) {
            maxId = c.id();
        }
    }
    contact.setId(maxId + 1);
    contacts.push_back(contact);
    saveAll(contacts);
    return contact.id();
}

bool FileStorage::update(const Contact& contact) {
    auto contacts = loadAll();
    for (auto& existing : contacts) {
        if (existing.id() == contact.id()) {
            existing = contact;
            return saveAll(contacts);
        }
    }
    return false;
}

bool FileStorage::remove(int id) {
    auto contacts = loadAll();
    auto it = std::remove_if(contacts.begin(), contacts.end(),
                             [id](const Contact& c) { return c.id() == id; });
    if (it == contacts.end()) {
        return false;
    }
    contacts.erase(it, contacts.end());
    return saveAll(contacts);
}
