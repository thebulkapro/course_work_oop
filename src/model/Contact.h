#ifndef PHONEBOOK_MODEL_CONTACT_H
#define PHONEBOOK_MODEL_CONTACT_H

#include "model/Date.h"
#include "model/PhoneNumber.h"

#include <string>
#include <vector>

class Contact {
public:
    Contact() = default;

    int id() const;
    void setId(int id);

    const std::string& firstName() const;
    void setFirstName(const std::string& firstName);

    const std::string& lastName() const;
    void setLastName(const std::string& lastName);

    const std::string& middleName() const;
    void setMiddleName(const std::string& middleName);

    const std::string& address() const;
    void setAddress(const std::string& address);

    const Date& birthDate() const;
    void setBirthDate(const Date& birthDate);

    const std::string& email() const;
    void setEmail(const std::string& email);

    const std::vector<PhoneNumber>& phones() const;
    void setPhones(const std::vector<PhoneNumber>& phones);
    void addPhone(const PhoneNumber& phone);
    void clearPhones();

    std::string phonesAsString() const;

private:
    int id_ = 0;
    std::string firstName_;
    std::string lastName_;
    std::string middleName_;
    std::string address_;
    Date birthDate_;
    std::string email_;
    std::vector<PhoneNumber> phones_;
};

#endif // PHONEBOOK_MODEL_CONTACT_H
