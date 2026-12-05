#ifndef UARMS_PERSON_H
#define UARMS_PERSON_H

#include <string>
#include <memory>

namespace uarms
{

    enum class Role
    {
        Guest = 0,
        Student,
        Faculty,
        Admin
    };

    std::string roleToString(Role role);
    Role stringToRole(const std::string &roleStr);

    class Person
    {
    protected:
        int personId_;
        std::string firstName_;
        std::string lastName_;
        std::string email_;
        std::string phone_;
        std::string dateOfBirth_;
        bool isActive_;

        static bool isValidEmail(const std::string &email);
        static bool isNonEmpty(const std::string &value);

    public:
        Person();
        Person(int personId,
               std::string firstName,
               std::string lastName,
               std::string email,
               std::string phone = "",
               std::string dateOfBirth = "",
               bool isActive = true);

        virtual ~Person() = default;

        int getPersonId() const noexcept;
        const std::string &getFirstName() const noexcept;
        const std::string &getLastName() const noexcept;
        std::string getFullName() const;
        const std::string &getEmail() const noexcept;
        const std::string &getPhone() const noexcept;
        const std::string &getDateOfBirth() const noexcept;
        bool getIsActive() const noexcept;

        void setPersonId(int id) noexcept;
        void setFirstName(const std::string &firstName);
        void setLastName(const std::string &lastName);
        void setEmail(const std::string &email);
        void setPhone(const std::string &phone);
        void setDateOfBirth(const std::string &dob);
        void setActive(bool active) noexcept;

        virtual Role getRole() const noexcept = 0;
        virtual std::string getRoleName() const = 0;
        virtual std::string getSummary() const;
        virtual void displayDetails() const = 0;
        virtual std::unique_ptr<Person> clone() const = 0;
    };

} // namespace uarms

#endif // UARMS_PERSON_H