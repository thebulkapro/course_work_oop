#include "core/PhoneBook.h"

#include "validation/Validator.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

bool SearchFilter::isEmpty() const {
    return Validator::trim(firstName).empty() &&
           Validator::trim(lastName).empty() &&
           Validator::trim(middleName).empty() &&
           Validator::trim(address).empty() &&
           Validator::trim(birthDate).empty() &&
           Validator::trim(email).empty() &&
           Validator::trim(phone).empty();
}

PhoneBook::PhoneBook(std::unique_ptr<IContactStorage> storage)
    : storage_(std::move(storage)) {
    if (!storage_) {
        throw std::invalid_argument("Хранилище контактов не может быть nullptr.");
    }
    reload();
}

void PhoneBook::reload() {
    contacts_ = storage_->loadAll();
}

bool PhoneBook::addContact(Contact& contact, std::string& errorMessage) {
    if (!Validator::validateAndNormalizeContact(contact, errorMessage)) {
        return false;
    }
    storage_->add(contact);
    contacts_.push_back(contact);
    return true;
}

bool PhoneBook::updateContact(Contact contact, std::string& errorMessage) {
    if (!Validator::validateAndNormalizeContact(contact, errorMessage)) {
        return false;
    }
    if (!storage_->update(contact)) {
        errorMessage = "Контакт с ID " + std::to_string(contact.id()) + " не найден.";
        return false;
    }
    for (auto& existing : contacts_) {
        if (existing.id() == contact.id()) {
            existing = contact;
            break;
        }
    }
    return true;
}

bool PhoneBook::removeContact(int id) {
    if (!storage_->remove(id)) {
        return false;
    }
    auto it = std::remove_if(contacts_.begin(), contacts_.end(),
                             [id](const Contact& c) { return c.id() == id; });
    contacts_.erase(it, contacts_.end());
    return true;
}

const Contact* PhoneBook::findById(int id) const {
    for (const auto& c : contacts_) {
        if (c.id() == id) {
            return &c;
        }
    }
    return nullptr;
}

const std::vector<Contact>& PhoneBook::getAll() const {
    return contacts_;
}

std::vector<Contact> PhoneBook::sortBy(SortField field, bool ascending) const {
    std::vector<Contact> result = contacts_;

    auto compareLess = [field](const Contact& a, const Contact& b) -> bool {
        switch (field) {
            case SortField::Id:
                return a.id() < b.id();
            case SortField::LastName:
                return Validator::toLowerUtf8(a.lastName()) < Validator::toLowerUtf8(b.lastName());
            case SortField::FirstName:
                return Validator::toLowerUtf8(a.firstName()) < Validator::toLowerUtf8(b.firstName());
            case SortField::MiddleName:
                return Validator::toLowerUtf8(a.middleName()) < Validator::toLowerUtf8(b.middleName());
            case SortField::Address:
                return Validator::toLowerUtf8(a.address()) < Validator::toLowerUtf8(b.address());
            case SortField::BirthDate:
                return a.birthDate() < b.birthDate();
            case SortField::Email:
                return Validator::toLowerUtf8(a.email()) < Validator::toLowerUtf8(b.email());
        }
        return a.id() < b.id();
    };

    std::stable_sort(result.begin(), result.end(), [&](const Contact& a, const Contact& b) {
        return ascending ? compareLess(a, b) : compareLess(b, a);
    });
    return result;
}

bool PhoneBook::containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    std::string cleanedNeedle = Validator::trim(needle);
    if (cleanedNeedle.empty()) {
        return true;
    }
    std::string lowerHaystack = Validator::toLowerUtf8(haystack);
    std::string lowerNeedle = Validator::toLowerUtf8(cleanedNeedle);
    return lowerHaystack.find(lowerNeedle) != std::string::npos;
}

std::vector<Contact> PhoneBook::search(const SearchFilter& filter) const {
    if (filter.isEmpty()) {
        return contacts_;
    }

    std::vector<Contact> result;
    for (const auto& c : contacts_) {
        if (!containsIgnoreCase(c.firstName(), filter.firstName)) continue;
        if (!containsIgnoreCase(c.lastName(), filter.lastName)) continue;
        if (!containsIgnoreCase(c.middleName(), filter.middleName)) continue;
        if (!containsIgnoreCase(c.address(), filter.address)) continue;
        if (!containsIgnoreCase(c.birthDate().toString(), filter.birthDate)) continue;
        if (!containsIgnoreCase(c.email(), filter.email)) continue;

        if (!Validator::trim(filter.phone).empty()) {
            bool phoneMatched = false;
            for (const auto& p : c.phones()) {
                if (containsIgnoreCase(p.number, filter.phone) ||
                    containsIgnoreCase(phoneTypeToRussian(p.type), filter.phone)) {
                    phoneMatched = true;
                    break;
                }
            }
            if (!phoneMatched) {
                continue;
            }
        }
        result.push_back(c);
    }
    return result;
}

std::string PhoneBook::storageDescription() const {
    return storage_->description();
}
