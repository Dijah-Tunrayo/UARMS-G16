#include "Person.h"
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace uarms
{

    std::string roleToString(Role role)
    {
        switch (role)
        {
        case Role::Student:
            return "STUDENT";
        case Role::Faculty:
            return "FACULTY";
        case Role::Admin:
            return "ADMIN";
        default:
            return "GUEST";
        }
    }

    Role stringToRole(const std::string &roleStr)
    {
        std::string upper = roleStr;
        std::transform(upper.begin(), upper.end(), upper.begin(),
                       [](unsigned char c)
                       { return static_cast<char>(std::toupper(c)); });

        if (upper == "STUDENT")
            return Role::Student;
        if (upper == "FACULTY")
            return Role::Faculty;
        if (upper == "ADMIN")
            return Role::Admin;
        return Role::Guest;
    }

    bool Person::isNonEmpty(const std::string &value)
    {
        return std::any_of(value.begin(), value.end(),
                           [](unsigned char c)
                           { return !std::isspace(c); });
    }

    bool Person::isValidEmail(const std::string &email)
    {
        auto atPos = email.find('@');
        if (atPos == std::string::npos || atPos == 0)
        {
            return false;
        }
        auto dotPos = email.find('.', atPos + 1);
        return dotPos != std::string::npos && dotPos < email.size() - 1;
    }

    Person::Person()
        : personId_(0),
          firstName_(""),
          lastName_(""),
          email_(""),
          phone_(""),
          dateOfBirth_(""),
          isActive_(true) {}

    Person::Person(int personId,
                   std::string firstName,
                   std::string lastName,
                   std::string email,
                   std::string phone,
                   std::string dateOfBirth,
                   bool isActive)
        : personId_(personId),
          firstName_(std::move(firstName)),
          lastName_(std::move(lastName)),
          email_(std::move(email)),
          phone_(std::move(phone)),
          dateOfBirth_(std::move(dateOfBirth)),
          isActive_(isActive)
    {
        if (!isNonEmpty(firstName_))
        {
            throw std::invalid_argument("First name cannot be empty.");
        }
        if (!isNonEmpty(lastName_))
        {
            throw std::invalid_argument("Last name cannot be empty.");
        }
        if (!isValidEmail(email_))
        {
            throw std::invalid_argument("Invalid email address: " + email_);
        }
    }

    int Person::getPersonId() const noexcept { return personId_; }
    const std::string &Person::getFirstName() const noexcept { return firstName_; }
    const std::string &Person::getLastName() const noexcept { return lastName_; }

    std::string Person::getFullName() const
    {
        return firstName_ + " " + lastName_;
    }

    const std::string &Person::getEmail() const noexcept { return email_; }
    const std::string &Person::getPhone() const noexcept { return phone_; }
    const std::string &Person::getDateOfBirth() const noexcept { return dateOfBirth_; }
    bool Person::getIsActive() const noexcept { return isActive_; }

    void Person::setPersonId(int id) noexcept { personId_ = id; }

    void Person::setFirstName(const std::string &firstName)
    {
        if (!isNonEmpty(firstName))
        {
            throw std::invalid_argument("First name cannot be empty.");
        }
        firstName_ = firstName;
    }

    void Person::setLastName(const std::string &lastName)
    {
        if (!isNonEmpty(lastName))
        {
            throw std::invalid_argument("Last name cannot be empty.");
        }
        lastName_ = lastName;
    }

    void Person::setEmail(const std::string &email)
    {
        if (!isValidEmail(email))
        {
            throw std::invalid_argument("Invalid email address: " + email);
        }
        email_ = email;
    }

    void Person::setPhone(const std::string &phone)
    {
        phone_ = phone;
    }

    void Person::setDateOfBirth(const std::string &dob)
    {
        dateOfBirth_ = dob;
    }

    void Person::setActive(bool active) noexcept
    {
        isActive_ = active;
    }

    std::string Person::getSummary() const
    {
        return "[" + getRoleName() + "] #" + std::to_string(personId_) +
               " - " + getFullName() + " (" + email_ + ")" +
               (isActive_ ? " [Active]" : " [Inactive]");
    }

}