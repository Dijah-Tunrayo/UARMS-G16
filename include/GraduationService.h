#pragma once
#include "DatabaseConnection.h"
#include <string>
#include <vector>

struct GraduationCandidate
{
    int studentId = 0;
    std::string fullName;
    std::string programmeName;
    int completedCredits = 0;
    double gpa = 0.0;
    double outstandingBalance = 0.0;
};

struct GraduatingRecord
{
    int studentId = 0;
    std::string fullName;
    std::string programmeName;
    int completedCredits = 0;
    double gpa = 0.0;
    std::string degreeClass;
};

class GraduationService
{
private:
    int requiredCredits_;
    double minimumGpa_;
    double maxBalance_;
    double firstClassMin_;
    double secondUpperMin_;
    double secondLowerMin_;
    double passMin_;

public:
    GraduationService(int requiredCredits = 120,
                      double minimumGpa = 2.00,
                      double maxBalance = 0.00,
                      double firstClassMin = 3.60,
                      double secondUpperMin = 3.00,
                      double secondLowerMin = 2.50,
                      double passMin = 2.00);

    void loadRulesFromDatabase(DatabaseConnection &db);
    bool isEligible(const GraduationCandidate &candidate) const;
    std::string classifyGpa(double gpa) const;
    std::vector<GraduatingRecord> evaluateCandidates(
        const std::vector<GraduationCandidate> &candidates) const;
};