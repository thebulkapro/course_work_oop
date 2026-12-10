#include "validation/Validator.h"

#include <cctype>
#include <cstdint>
#include <regex>
#include <vector>

namespace {

bool utf8ToWstring(const std::string& input, std::wstring& output) {
    output.clear();
    std::size_t i = 0;
    const std::size_t n = input.size();
    while (i < n) {
        unsigned char c = static_cast<unsigned char>(input[i]);
        std::uint32_t codepoint = 0;
        if (c < 0x80) {
            codepoint = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0) {
            if (i + 1 >= n) return false;
            unsigned char c1 = static_cast<unsigned char>(input[i + 1]);
            if ((c1 & 0xC0) != 0x80) return false;
            codepoint = ((c & 0x1F) << 6) | (c1 & 0x3F);
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            if (i + 2 >= n) return false;
            unsigned char c1 = static_cast<unsigned char>(input[i + 1]);
            unsigned char c2 = static_cast<unsigned char>(input[i + 2]);
            if ((c1 & 0xC0) != 0x80 || (c2 & 0xC0) != 0x80) return false;
            codepoint = ((c & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            if (i + 3 >= n) return false;
            unsigned char c1 = static_cast<unsigned char>(input[i + 1]);
            unsigned char c2 = static_cast<unsigned char>(input[i + 2]);
            unsigned char c3 = static_cast<unsigned char>(input[i + 3]);
            if ((c1 & 0xC0) != 0x80 || (c2 & 0xC0) != 0x80 || (c3 & 0xC0) != 0x80) return false;
            codepoint = ((c & 0x07) << 18) | ((c1 & 0x3F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
            i += 4;
        } else {
            return false;
        }
        output.push_back(static_cast<wchar_t>(codepoint));
    }
    return true;
}

void appendUtf8Codepoint(std::string& out, std::uint32_t cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

} // namespace

std::string Validator::trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

std::string Validator::toLowerUtf8(const std::string& text) {
    std::wstring wide;
    if (!utf8ToWstring(text, wide)) {
        std::string fallback = text;
        for (char& ch : fallback) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return fallback;
    }
    std::string result;
    result.reserve(text.size());
    for (wchar_t wc : wide) {
        std::uint32_t cp = static_cast<std::uint32_t>(wc);
        if (cp >= 'A' && cp <= 'Z') {
            cp += 32;
        } else if (cp >= 0x0410 && cp <= 0x042F) { // Cyrillic А-Я
            cp += 0x20;
        } else if (cp == 0x0401) { // Cyrillic Ё
            cp = 0x0451;           // Cyrillic ё
        }
        appendUtf8Codepoint(result, cp);
    }
    return result;
}

std::string Validator::normalizeName(const std::string& name) {
    return trim(name);
}

bool Validator::isValidName(const std::string& name) {
    std::string cleaned = normalizeName(name);
    if (cleaned.empty()) {
        return false;
    }
    std::wstring wide;
    if (!utf8ToWstring(cleaned, wide)) {
        return false;
    }
    // Starts with a letter (Latin or Cyrillic), contains only letters/digits/hyphen/space,
    // and cannot end with a hyphen (trailing spaces were already trimmed).
    static const std::wregex namePattern(
        L"^[A-Za-z\u0410-\u042F\u0430-\u044F\u0401\u0451]"
        L"([A-Za-z\u0410-\u042F\u0430-\u044F\u0401\u04510-9 -]*"
        L"[A-Za-z\u0410-\u042F\u0430-\u044F\u0401\u04510-9])?$"
    );
    return std::regex_match(wide, namePattern);
}

std::string Validator::normalizePhone(const std::string& phone) {
    return trim(phone);
}

bool Validator::isValidPhone(const std::string& phone) {
    std::string cleaned = normalizePhone(phone);
    // Allowed formats:
    // +78121234567, 88121234567,
    // +7(812)1234567, 8(812)1234567,
    // +7(812)123-45-67, 8(812)123-45-67
    static const std::regex phonePattern(
        R"(^(\+7|8)(\d{10}|\(\d{3}\)\d{7}|\(\d{3}\)\d{3}-\d{2}-\d{2})$)"
    );
    return std::regex_match(cleaned, phonePattern);
}

std::string Validator::normalizeEmail(const std::string& email) {
    std::string cleaned = trim(email);
    static const std::regex spacesAroundAt(R"(\s*@\s*)");
    return std::regex_replace(cleaned, spacesAroundAt, "@");
}

bool Validator::isValidEmail(const std::string& email) {
    std::string cleaned = normalizeEmail(email);
    static const std::regex emailPattern(
        R"(^[A-Za-z0-9]+@[A-Za-z0-9]+(\.[A-Za-z0-9]+)*$)"
    );
    return std::regex_match(cleaned, emailPattern);
}

bool Validator::isValidBirthDate(const Date& date) {
    if (date.isEmpty()) {
        return true; // Optional field
    }
    return date.isValid() && date.isBeforeToday();
}

bool Validator::parseAndValidateBirthDate(const std::string& text, Date& outDate) {
    std::string cleaned = trim(text);
    if (cleaned.empty()) {
        outDate = Date();
        return true;
    }
    Date parsed;
    if (!Date::fromString(cleaned, parsed)) {
        return false;
    }
    if (!parsed.isBeforeToday()) {
        return false;
    }
    outDate = parsed;
    return true;
}

bool Validator::validateAndNormalizeContact(Contact& contact, std::string& errorMessage) {
    std::string firstName = normalizeName(contact.firstName());
    if (firstName.empty() || !isValidName(firstName)) {
        errorMessage = "Некорректное имя: должно начинаться с буквы, содержать только буквы, цифры, пробел и дефис, и не оканчиваться на дефис.";
        return false;
    }

    std::string lastName = normalizeName(contact.lastName());
    if (lastName.empty() || !isValidName(lastName)) {
        errorMessage = "Некорректная фамилия: должна начинаться с буквы, содержать только буквы, цифры, пробел и дефис, и не оканчиваться на дефис.";
        return false;
    }

    std::string middleName = normalizeName(contact.middleName());
    if (!middleName.empty() && !isValidName(middleName)) {
        errorMessage = "Некорректное отчество: должно начинаться с буквы, содержать только буквы, цифры, пробел и дефис, и не оканчиваться на дефис.";
        return false;
    }

    std::string address = trim(contact.address());

    if (!isValidBirthDate(contact.birthDate())) {
        errorMessage = "Некорректная дата рождения: дата должна быть календарно верной и строго меньше текущей даты.";
        return false;
    }

    std::string email = normalizeEmail(contact.email());
    if (email.empty() || !isValidEmail(email)) {
        errorMessage = "Некорректный email: допускаются только латинские буквы и цифры в имени пользователя и домене, разделённые @.";
        return false;
    }

    if (contact.phones().empty()) {
        errorMessage = "Необходимо указать хотя бы один телефонный номер.";
        return false;
    }

    std::vector<PhoneNumber> cleanedPhones;
    cleanedPhones.reserve(contact.phones().size());
    for (const auto& phone : contact.phones()) {
        std::string cleanedNumber = normalizePhone(phone.number);
        if (!isValidPhone(cleanedNumber)) {
            errorMessage = "Некорректный формат телефонного номера: " + phone.number;
            return false;
        }
        cleanedPhones.push_back(PhoneNumber{phone.type, cleanedNumber});
    }

    contact.setFirstName(firstName);
    contact.setLastName(lastName);
    contact.setMiddleName(middleName);
    contact.setAddress(address);
    contact.setEmail(email);
    contact.setPhones(cleanedPhones);
    errorMessage.clear();
    return true;
}
