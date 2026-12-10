#include "model/Contact.h"

#include <sstream>

int Contact::id() const {
    return id_;
}

void Contact::setId(int id) {
    id_ = id;
}

const std::string& Contact::firstName() const {
    return firstName_;
}

void Contact::setFirstName(const std::string& firstName) {
    firstName_ = firstName;
}

const std::string& Contact::lastName() const {
    return lastName_;
}

void Contact::setLastName(const std::string& lastName) {
    lastName_ = lastName;
}

const std::string& Contact::middleName() const {
    return middleName_;
}

void Contact::setMiddleName(const std::string& middleName) {
    middleName_ = middleName;
}

const std::string& Contact::address() const {
    return address_;
}

void Contact::setAddress(const std::string& address) {
    address_ = address;
}

const Date& Contact::birthDate() const {
    return birthDate_;
}

void Contact::setBirthDate(const Date& birthDate) {
    birthDate_ = birthDate;
}

const std::string& Contact::email() const {
    return email_;
}

void Contact::setEmail(const std::string& email) {
    email_ = email;
}

const std::vector<PhoneNumber>& Contact::phones() const {
    return phones_;
}

void Contact::setPhones(const std::vector<PhoneNumber>& phones) {
    phones_ = phones;
}

void Contact::addPhone(const PhoneNumber& phone) {
    phones_.push_back(phone);
}

void Contact::clearPhones() {
    phones_.clear();
}

std::string Contact::phonesAsString() const {
    std::ostringstream oss;
    for (std::size_t i = 0; i < phones_.size(); ++i) {
        if (i > 0) {
            oss << "; ";
        }
        oss << phoneTypeToRussian(phones_[i].type) << ": " << phones_[i].number;
    }
    return oss.str();
}
