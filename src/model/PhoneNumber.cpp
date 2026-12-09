#include "model/PhoneNumber.h"

std::string phoneTypeToCode(PhoneType type) {
    switch (type) {
        case PhoneType::Work:
            return "WORK";
        case PhoneType::Home:
            return "HOME";
        case PhoneType::Service:
            return "SERVICE";
    }
    return "WORK";
}

bool phoneTypeFromCode(const std::string& code, PhoneType& outType) {
    if (code == "WORK") {
        outType = PhoneType::Work;
        return true;
    }
    if (code == "HOME") {
        outType = PhoneType::Home;
        return true;
    }
    if (code == "SERVICE") {
        outType = PhoneType::Service;
        return true;
    }
    return false;
}

std::string phoneTypeToRussian(PhoneType type) {
    switch (type) {
        case PhoneType::Work:
            return "Рабочий";
        case PhoneType::Home:
            return "Домашний";
        case PhoneType::Service:
            return "Служебный";
    }
    return "Рабочий";
}
