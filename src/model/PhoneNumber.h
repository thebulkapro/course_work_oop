#ifndef PHONEBOOK_MODEL_PHONENUMBER_H
#define PHONEBOOK_MODEL_PHONENUMBER_H

#include <string>

enum class PhoneType {
    Work,
    Home,
    Service
};

struct PhoneNumber {
    PhoneType type = PhoneType::Work;
    std::string number;

    bool operator==(const PhoneNumber& other) const {
        return type == other.type && number == other.number;
    }
};

std::string phoneTypeToCode(PhoneType type);
bool phoneTypeFromCode(const std::string& code, PhoneType& outType);
std::string phoneTypeToRussian(PhoneType type);

#endif // PHONEBOOK_MODEL_PHONENUMBER_H
