#include "model/Date.h"

#include <ctime>
#include <iomanip>
#include <regex>
#include <sstream>

Date::Date() : day_(0), month_(0), year_(0), empty_(true) {}

Date::Date(int day, int month, int year)
    : day_(day), month_(month), year_(year), empty_(false) {}

bool Date::isEmpty() const {
    return empty_;
}

int Date::day() const {
    return day_;
}

int Date::month() const {
    return month_;
}

int Date::year() const {
    return year_;
}

bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Date::daysInMonth(int month, int year) {
    switch (month) {
        case 1: case 3: case 5: case 7: case 8: case 10: case 12:
            return 31;
        case 4: case 6: case 9: case 11:
            return 30;
        case 2:
            return isLeapYear(year) ? 29 : 28;
        default:
            return 0;
    }
}

bool Date::isValid() const {
    if (empty_) {
        return false;
    }
    if (year_ < 1 || year_ > 9999) {
        return false;
    }
    if (month_ < 1 || month_ > 12) {
        return false;
    }
    int maxDay = daysInMonth(month_, year_);
    return day_ >= 1 && day_ <= maxDay;
}

Date Date::today() {
    std::time_t now = std::time(nullptr);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif
    return Date(localTime.tm_mday, localTime.tm_mon + 1, localTime.tm_year + 1900);
}

bool Date::isBeforeToday() const {
    if (!isValid()) {
        return false;
    }
    return *this < today();
}

bool Date::fromString(const std::string& text, Date& result) {
    static const std::regex pattern(R"(^\s*(\d{2})\.(\d{2})\.(\d{4})\s*$)");
    std::smatch match;
    if (!std::regex_match(text, match, pattern)) {
        return false;
    }
    int d = std::stoi(match[1].str());
    int m = std::stoi(match[2].str());
    int y = std::stoi(match[3].str());
    Date parsed(d, m, y);
    if (!parsed.isValid()) {
        return false;
    }
    result = parsed;
    return true;
}

bool Date::fromIsoString(const std::string& text, Date& result) {
    static const std::regex pattern(R"(^\s*(\d{4})-(\d{2})-(\d{2})\s*$)");
    std::smatch match;
    if (!std::regex_match(text, match, pattern)) {
        return false;
    }
    int y = std::stoi(match[1].str());
    int m = std::stoi(match[2].str());
    int d = std::stoi(match[3].str());
    Date parsed(d, m, y);
    if (!parsed.isValid()) {
        return false;
    }
    result = parsed;
    return true;
}

std::string Date::toString() const {
    if (empty_) {
        return "";
    }
    std::ostringstream oss;
    oss << std::setw(2) << std::setfill('0') << day_ << '.'
        << std::setw(2) << std::setfill('0') << month_ << '.'
        << std::setw(4) << std::setfill('0') << year_;
    return oss.str();
}

std::string Date::toIsoString() const {
    if (empty_) {
        return "";
    }
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << year_ << '-'
        << std::setw(2) << std::setfill('0') << month_ << '-'
        << std::setw(2) << std::setfill('0') << day_;
    return oss.str();
}

bool Date::operator==(const Date& other) const {
    if (empty_ && other.empty_) {
        return true;
    }
    return empty_ == other.empty_ &&
           year_ == other.year_ &&
           month_ == other.month_ &&
           day_ == other.day_;
}

bool Date::operator!=(const Date& other) const {
    return !(*this == other);
}

bool Date::operator<(const Date& other) const {
    if (empty_ != other.empty_) {
        return empty_;
    }
    if (year_ != other.year_) {
        return year_ < other.year_;
    }
    if (month_ != other.month_) {
        return month_ < other.month_;
    }
    return day_ < other.day_;
}

bool Date::operator<=(const Date& other) const {
    return (*this < other) || (*this == other);
}

bool Date::operator>(const Date& other) const {
    return other < *this;
}

bool Date::operator>=(const Date& other) const {
    return !(*this < other);
}
