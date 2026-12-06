#pragma once
#include "Transcript.h"
#include "GraduationService.h"
#include "Fee.h"
#include <string>
#include <vector>

class ReportGenerator
{
public:
    std::string renderTranscript(const Transcript &transcript) const;
    std::string renderGraduatingList(const std::vector<GraduatingRecord> &list) const;
    std::string renderFinancialStatus(const std::vector<Fee> &fees) const;
    void writeReportFile(const std::string &filename, const std::string &reportText) const;
};