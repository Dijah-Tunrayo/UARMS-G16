#include "GraduationService.h"
#include <algorithm>

using namespace std;

GraduationService::GraduationService(int requiredCredits,
                                     double minimumGpa,
                                     double maxBalance,
                                     double firstClassMin,
                                     double secondUpperMin,
                                     double secondLowerMin,
                                     double passMin)
    : requiredCredits_(requiredCredits),
      minimumGpa_(minimumGpa),
      maxBalance_(maxBalance),
      firstClassMin_(firstClassMin),
      secondUpperMin_(secondUpperMin),
      secondLowerMin_(secondLowerMin),
      passMin_(passMin) {}

void GraduationService::loadRulesFromDatabase(DatabaseConnection & /*db*/)
{
}

bool GraduationService::isEligible(const GraduationCandidate &candidate) const
{
    return candidate.completedCredits >= requiredCredits_ &&
           candidate.gpa >= minimumGpa_ &&
           candidate.outstandingBalance <= maxBalance_;
}

string GraduationService::classifyGpa(double gpa) const
{
    if (gpa >= firstClassMin_)
        return "First Class Honours";
    if (gpa >= secondUpperMin_)
        return "Second Class Upper";
    if (gpa >= secondLowerMin_)
        return "Second Class Lower";
    if (gpa >= passMin_)
        return "Third Class / Pass";
    return "Below Classification Threshold";
}

vector<GraduatingRecord> GraduationService::evaluateCandidates(
    const vector<GraduationCandidate> &candidates) const
{
    vector<GraduatingRecord> graduating;
    for (const auto &c : candidates)
    {
        if (isEligible(c))
        {
            graduating.push_back({c.studentId,
                                  c.fullName,
                                  c.programmeName,
                                  c.completedCredits,
                                  c.gpa,
                                  classifyGpa(c.gpa)});
        }
    }

    sort(graduating.begin(), graduating.end(),
         [](const GraduatingRecord &a, const GraduatingRecord &b)
         {
             if (a.gpa != b.gpa)
                 return a.gpa > b.gpa;
             return a.studentId < b.studentId;
         });

    return graduating;
}