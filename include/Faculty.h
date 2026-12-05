#ifndef UARMS_FACULTY_H
#define UARMS_FACULTY_H

#include "Person.h"
#include <string>
#include <memory>

namespace uarms
{

    class Faculty : public Person
    {
    private:
        std::string staffCode_;
        int departmentId_;
        std::string academicRank_;
        std::string specialization_;

    public:
        Faculty();
        Faculty(int personId,
                std::string firstName,
                std::string lastName,
                std::string email,
                std::string staffCode,
                int departmentId,
                std::string academicRank = "Lecturer",
                std::string specialization = "",
                std::string phone = "",
                std::string dateOfBirth = "",
                bool isActive = true);

        const std::string &getStaffCode() const noexcept;
        int getDepartmentId() const noexcept;
        const std::string &getAcademicRank() const noexcept;
        const std::string &getSpecialization() const noexcept;

        void setStaffCode(const std::string &staffCode);
        void setDepartmentId(int departmentId);
        void setAcademicRank(const std::string &academicRank);
        void setSpecialization(const std::string &specialization);

        Role getRole() const noexcept override;
        std::string getRoleName() const override;
        std::string getSummary() const override;
        void displayDetails() const override;
        std::unique_ptr<Person> clone() const override;
    };

}

#endif