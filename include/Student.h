#ifndef UARMS_STUDENT_H
#define UARMS_STUDENT_H

#include "Person.h"
#include <string>
#include <memory>

namespace uarms
{

    class Student : public Person
    {
    private:
        std::string studentNumber_;
        int programmeId_;
        int admissionYear_;
        int currentLevel_;

    public:
        Student();
        Student(int personId,
                std::string firstName,
                std::string lastName,
                std::string email,
                std::string studentNumber,
                int programmeId,
                int admissionYear,
                int currentLevel = 100,
                std::string phone = "",
                std::string dateOfBirth = "",
                bool isActive = true);

        const std::string &getStudentNumber() const noexcept;
        int getProgrammeId() const noexcept;
        int getAdmissionYear() const noexcept;
        int getCurrentLevel() const noexcept;

        void setStudentNumber(const std::string &studentNumber);
        void setProgrammeId(int programmeId);
        void setAdmissionYear(int admissionYear);
        void setCurrentLevel(int currentLevel);

        Role getRole() const noexcept override;
        std::string getRoleName() const override;
        std::string getSummary() const override;
        void displayDetails() const override;
        std::unique_ptr<Person> clone() const override;
    };

}

#endif