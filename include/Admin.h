#ifndef UARMS_ADMIN_H
#define UARMS_ADMIN_H

#include "Person.h"
#include <string>
#include <memory>

namespace uarms
{

    class Admin : public Person
    {
    private:
        std::string adminCode_;
        std::string officeLocation_;
        int privilegeLevel_;

    public:
        Admin();
        Admin(int personId,
              std::string firstName,
              std::string lastName,
              std::string email,
              std::string adminCode,
              std::string officeLocation = "",
              int privilegeLevel = 1,
              std::string phone = "",
              std::string dateOfBirth = "",
              bool isActive = true);

        const std::string &getAdminCode() const noexcept;
        const std::string &getOfficeLocation() const noexcept;
        int getPrivilegeLevel() const noexcept;

        void setAdminCode(const std::string &adminCode);
        void setOfficeLocation(const std::string &officeLocation);
        void setPrivilegeLevel(int privilegeLevel);

        Role getRole() const noexcept override;
        std::string getRoleName() const override;
        std::string getSummary() const override;
        void displayDetails() const override;
        std::unique_ptr<Person> clone() const override;
    };

}

#endif