#ifndef PHONEBOOK_VALIDATION_VALIDATOR_H
#define PHONEBOOK_VALIDATION_VALIDATOR_H

#include "model/Contact.h"
#include "model/Date.h"

#include <string>

class Validator {
public:
    static std::string trim(const std::string& text);
    static std::string toLowerUtf8(const std::string& text);

    static std::string normalizeName(const std::string& name);
    static bool isValidName(const std::string& name);

    static std::string normalizePhone(const std::string& phone);
    static bool isValidPhone(const std::string& phone);

    static std::string normalizeEmail(const std::string& email);
    static bool isValidEmail(const std::string& email);

    static bool isValidBirthDate(const Date& date);
    static bool parseAndValidateBirthDate(const std::string& text, Date& outDate);

    // Normalizes fields in-place and checks all required & optional constraints.
    static bool validateAndNormalizeContact(Contact& contact, std::string& errorMessage);
};

#endif // PHONEBOOK_VALIDATION_VALIDATOR_H
