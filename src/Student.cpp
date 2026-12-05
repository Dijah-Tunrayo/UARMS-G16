#include "Student.h"
#include <iostream>
#include <stdexcept>
#include <utility>

namespace uarms
{

    Student::Student()
        : Person(),
          studentNumber_(""),
          programmeId_(0),
          admissionYear_(2026),
          currentLevel_(100) {}

    Student::Student(int personId,
                     std::string firstName,
                     std::string lastName,
                     std::string email,
                     std::string studentNumber,
                     int programmeId,
                     int admissionYear,
                     int currentLevel,
                     std::string phone,
                     std::string dateOfBirth,
                     bool isActive)
        : Person(personId, std::move(firstName), std::move(lastName),
                 std::move(email), std::move(phone), std::move(dateOfBirth), isActive),
          studentNumber_(std::move(studentNumber)),
          programmeId_(programmeId),
          admissionYear_(admissionYear),
          currentLevel_(currentLevel)
    {
        setStudentNumber(studentNumber_);
        setProgrammeId(programmeId_);
        setAdmissionYear(admissionYear_);
        setCurrentLevel(currentLevel_);
    }

    const std::string &Student::getStudentNumber() const noexcept { return studentNumber_; }
    int Student::getProgrammeId() const noexcept { return programmeId_; }
    int Student::getAdmissionYear() const noexcept { return admissionYear_; }
    int Student::getCurrentLevel() const noexcept { return currentLevel_; }

    void Student::setStudentNumber(const std::string &studentNumber)
    {
        if (!isNonEmpty(studentNumber))
        {
            throw std::invalid_argument("Student number cannot be empty.");
        }
        studentNumber_ = studentNumber;
    }

    void Student::setProgrammeId(int programmeId)
    {
        if (programmeId <= 0)
        {
            throw std::invalid_argument("Programme ID must be positive.");
        }
        programmeId_ = programmeId;
    }

    void Student::setAdmissionYear(int admissionYear)
    {
        if (admissionYear < 1950 || admissionYear > 2100)
        {
            throw std::invalid_argument("Invalid admission year.");
        }
        admissionYear_ = admissionYear;
    }

    void Student::setCurrentLevel(int currentLevel)
    {
        if (currentLevel <= 0)
        {
            throw std::invalid_argument("Current level must be positive.");
        }
        currentLevel_ = currentLevel;
    }

    Role Student::getRole() const noexcept { return Role::Student; }
    std::string Student::getRoleName() const { return "STUDENT"; }

    std::string Student::getSummary() const
    {
        return Person::getSummary() + " | ID: " + studentNumber_ +
               " | Level " + std::to_string(currentLevel_);
    }

    void Student::displayDetails() const
    {
        std::cout << "=== Student Record ===\n"
                  << "Person ID     : " << personId_ << "\n"
                  << "Student No.   : " << studentNumber_ << "\n"
                  << "Name          : " << getFullName() << "\n"
                  << "Email         : " << email_ << "\n"
                  << "Phone         : " << (phone_.empty() ? "N/A" : phone_) << "\n"
                  << "Date of Birth : " << (dateOfBirth_.empty() ? "N/A" : dateOfBirth_) << "\n"
                  << "Programme ID  : " << programmeId_ << "\n"
                  << "Admission Year: " << admissionYear_ << "\n"
                  << "Level         : " << currentLevel_ << "\n"
                  << "Status        : " << (isActive_ ? "Active" : "Inactive") << "\n";
    }

    std::unique_ptr<Person> Student::clone() const
    {
        return std::make_unique<Student>(*this);
    }

}