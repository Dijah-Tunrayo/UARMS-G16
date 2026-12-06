#pragma once
#include "Student.h"
#include "DatabaseConnection.h"
#include <string>
#include <vector>
#include <iostream>

class Fee
{
private:
    int feeId_;
    int studentId_;
    std::string semester_;
    std::string description_;
    double amountDue_;
    double amountPaid_;
    std::string status_;

    void refreshStatus();

public:
    Fee();
    Fee(int feeId, int studentId, const std::string &semester,
        const std::string &description, double amountDue, double amountPaid = 0.0);

    int getFeeId() const;
    int getStudentId() const;
    std::string getSemester() const;
    std::string getDescription() const;
    double getAmountDue() const;
    double getAmountPaid() const;
    double getOutstandingBalance() const;
    std::string getStatus() const;

    void setAmountDue(double amountDue);
    void applyPayment(double amount);

    void bindStudent(const Student &student, int studentId);

    bool save(DatabaseConnection &db) const;
    bool updateBalance(DatabaseConnection &db) const;
    static std::vector<Fee> fetchByStudent(DatabaseConnection &db, int studentId);

    bool operator<(const Fee &other) const;
    friend std::ostream &operator<<(std::ostream &os, const Fee &fee);
};