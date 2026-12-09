#ifndef PHONEBOOK_MODEL_DATE_H
#define PHONEBOOK_MODEL_DATE_H

#include <string>

class Date {
public:
    Date();
    Date(int day, int month, int year);

    bool isEmpty() const;
    int day() const;
    int month() const;
    int year() const;

    bool isValid() const;
    bool isBeforeToday() const;

    static bool isLeapYear(int year);
    static int daysInMonth(int month, int year);
    static Date today();
    static bool fromString(const std::string& text, Date& result);
    static bool fromIsoString(const std::string& text, Date& result);

    std::string toString() const;
    std::string toIsoString() const;

    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;
    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator>=(const Date& other) const;

private:
    int day_;
    int month_;
    int year_;
    bool empty_;
};

#endif // PHONEBOOK_MODEL_DATE_H
