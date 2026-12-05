#include "Faculty.h"
#include <iostream>
#include <stdexcept>
#include <utility>

namespace uarms
{

    Faculty::Faculty()
        : Person(),
          staffCode_(""),
          departmentId_(0),
          academicRank_("Lecturer"),
          specialization_("") {}

    Faculty::Faculty(int personId,
                     std::string firstName,
                     std::string lastName,
                     std::string email,
                     std::string staffCode,
                     int departmentId,
                     std::string academicRank,
                     std::string specialization,
                     std::string phone,
                     std::string dateOfBirth,
                     bool isActive)
        : Person(personId, std::move(firstName), std::move(lastName),
                 std::move(email), std::move(phone), std::move(dateOfBirth), isActive),
          staffCode_(std::move(staffCode)),
          departmentId_(departmentId),
          academicRank_(std::move(academicRank)),
          specialization_(std::move(specialization))
    {
        setStaffCode(staffCode_);
        setDepartmentId(departmentId_);
        setAcademicRank(academicRank_);
    }

    const std::string &Faculty::getStaffCode() const noexcept { return staffCode_; }
    int Faculty::getDepartmentId() const noexcept { return departmentId_; }
    const std::string &Faculty::getAcademicRank() const noexcept { return academicRank_; }
    const std::string &Faculty::getSpecialization() const noexcept { return specialization_; }

    void Faculty::setStaffCode(const std::string &staffCode)
    {
        if (!isNonEmpty(staffCode))
        {
            throw std::invalid_argument("Faculty staff code cannot be empty.");
        }
        staffCode_ = staffCode;
    }

    void Faculty::setDepartmentId(int departmentId)
    {
        if (departmentId <= 0)
        {
            throw std::invalid_argument("Department ID must be positive.");
        }
        departmentId_ = departmentId;
    }

    void Faculty::setAcademicRank(const std::string &academicRank)
    {
        if (!isNonEmpty(academicRank))
        {
            throw std::invalid_argument("Academic rank cannot be empty.");
        }
        academicRank_ = academicRank;
    }

    void Faculty::setSpecialization(const std::string &specialization)
    {
        specialization_ = specialization;
    }

    Role Faculty::getRole() const noexcept { return Role::Faculty; }
    std::string Faculty::getRoleName() const { return "FACULTY"; }

    std::string Faculty::getSummary() const
    {
        return Person::getSummary() + " | Staff: " + staffCode_ +
               " | Rank: " + academicRank_;
    }

    void Faculty::displayDetails() const
    {
        std::cout << "=== Faculty Record ===\n"
                  << "Person ID     : " << personId_ << "\n"
                  << "Staff Code    : " << staffCode_ << "\n"
                  << "Name          : " << getFullName() << "\n"
                  << "Email         : " << email_ << "\n"
                  << "Phone         : " << (phone_.empty() ? "N/A" : phone_) << "\n"
                  << "Date of Birth : " << (dateOfBirth_.empty() ? "N/A" : dateOfBirth_) << "\n"
                  << "Department ID : " << departmentId_ << "\n"
                  << "Rank          : " << academicRank_ << "\n"
                  << "Specialization: " << (specialization_.empty() ? "N/A" : specialization_) << "\n"
                  << "Status        : " << (isActive_ ? "Active" : "Inactive") << "\n";
    }

    std::unique_ptr<Person> Faculty::clone() const
    {
        return std::make_unique<Faculty>(*this);
    }

}