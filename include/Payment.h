#pragma once
#include "Fee.h"
#include "DatabaseConnection.h"
#include <string>
#include <vector>
#include <iostream>

class Payment
{
private:
    int paymentId_;
    int feeId_;
    int studentId_;
    double amount_;
    std::string paymentMethod_;
    std::string referenceCode_;

public:
    Payment();
    Payment(int paymentId, int feeId, int studentId, double amount,
            const std::string &paymentMethod, const std::string &referenceCode);

    int getPaymentId() const;
    int getFeeId() const;
    int getStudentId() const;
    double getAmount() const;
    std::string getPaymentMethod() const;
    std::string getReferenceCode() const;

    void processAgainst(Fee &targetFee);

    bool save(DatabaseConnection &db) const;
    static std::vector<Payment> fetchByFee(DatabaseConnection &db, int feeId);

    bool operator<(const Payment &other) const;
    friend std::ostream &operator<<(std::ostream &os, const Payment &payment);
};