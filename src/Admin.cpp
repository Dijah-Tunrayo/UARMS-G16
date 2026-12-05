#include "Admin.h"
#include <iostream>
#include <stdexcept>
#include <utility>

namespace uarms
{

    Admin::Admin()
        : Person(),
          adminCode_(""),
          officeLocation_(""),
          privilegeLevel_(1) {}

    Admin::Admin(int personId,
                 std::string firstName,
                 std::string lastName,
                 std::string email,
                 std::string adminCode,
                 std::string officeLocation,
                 int privilegeLevel,
                 std::string phone,
                 std::string dateOfBirth,
                 bool isActive)
        : Person(personId, std::move(firstName), std::move(lastName),
                 std::move(email), std::move(phone), std::move(dateOfBirth), isActive),
          adminCode_(std::move(adminCode)),
          officeLocation_(std::move(officeLocation)),
          privilegeLevel_(privilegeLevel)
    {
        setAdminCode(adminCode_);
        setPrivilegeLevel(privilegeLevel_);
    }

    const std::string &Admin::getAdminCode() const noexcept { return adminCode_; }
    const std::string &Admin::getOfficeLocation() const noexcept { return officeLocation_; }
    int Admin::getPrivilegeLevel() const noexcept { return privilegeLevel_; }

    void Admin::setAdminCode(const std::string &adminCode)
    {
        if (!isNonEmpty(adminCode))
        {
            throw std::invalid_argument("Admin code cannot be empty.");
        }
        adminCode_ = adminCode;
    }

    void Admin::setOfficeLocation(const std::string &officeLocation)
    {
        officeLocation_ = officeLocation;
    }

    void Admin::setPrivilegeLevel(int privilegeLevel)
    {
        if (privilegeLevel < 1 || privilegeLevel > 10)
        {
            throw std::invalid_argument("Privilege level must be between 1 and 10.");
        }
        privilegeLevel_ = privilegeLevel;
    }

    Role Admin::getRole() const noexcept { return Role::Admin; }
    std::string Admin::getRoleName() const { return "ADMIN"; }

    std::string Admin::getSummary() const
    {
        return Person::getSummary() + " | Admin: " + adminCode_ +
               " | Priv: " + std::to_string(privilegeLevel_);
    }

    void Admin::displayDetails() const
    {
        std::cout << "=== Administrator Record ===\n"
                  << "Person ID       : " << personId_ << "\n"
                  << "Admin Code      : " << adminCode_ << "\n"
                  << "Name            : " << getFullName() << "\n"
                  << "Email           : " << email_ << "\n"
                  << "Phone           : " << (phone_.empty() ? "N/A" : phone_) << "\n"
                  << "Date of Birth   : " << (dateOfBirth_.empty() ? "N/A" : dateOfBirth_) << "\n"
                  << "Office          : " << (officeLocation_.empty() ? "N/A" : officeLocation_) << "\n"
                  << "Privilege Level : " << privilegeLevel_ << "\n"
                  << "Status          : " << (isActive_ ? "Active" : "Inactive") << "\n";
    }

    std::unique_ptr<Person> Admin::clone() const
    {
        return std::make_unique<Admin>(*this);
    }

}