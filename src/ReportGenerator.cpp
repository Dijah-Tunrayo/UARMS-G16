#include "ReportGenerator.h"
#include <sstream>
#include <iomanip>
#include <fstream>
#include <stdexcept>

using namespace std;

string ReportGenerator::renderTranscript(const Transcript &transcript) const
{
    return transcript.toString();
}

string ReportGenerator::renderGraduatingList(
    const vector<GraduatingRecord> &list) const
{
    ostringstream oss;
    oss << "==================================================\n"
        << "GRADUATING LIST (" << list.size() << " eligible)\n"
        << "--------------------------------------------------\n";
    for (const auto &g : list)
    {
        oss << fixed << setprecision(2)
            << g.studentId << " | " << g.fullName << " | " << g.programmeName
            << " | GPA: " << g.gpa << " | " << g.degreeClass << "\n";
    }
    oss << "==================================================\n";
    return oss.str();
}

string ReportGenerator::renderFinancialStatus(const vector<Fee> &fees) const
{
    ostringstream oss;
    double dueSum = 0.0, paidSum = 0.0, balSum = 0.0;
    oss << "==================================================\n"
        << "FINANCIAL SUMMARY REPORT\n"
        << "--------------------------------------------------\n";
    for (const auto &f : fees)
    {
        oss << f << "\n";
        dueSum += f.getAmountDue();
        paidSum += f.getAmountPaid();
        balSum += f.getOutstandingBalance();
    }
    oss << "--------------------------------------------------\n"
        << fixed << setprecision(2)
        << "Total Due: " << dueSum << " | Total Paid: " << paidSum
        << " | Total Balance: " << balSum << "\n"
        << "==================================================\n";
    return oss.str();
}

void ReportGenerator::writeReportFile(const string &filename,
                                      const string &reportText) const
{
    ofstream out(filename);
    if (!out.is_open())
    {
        throw runtime_error("Cannot open output file: " + filename);
    }
    out << reportText;
}