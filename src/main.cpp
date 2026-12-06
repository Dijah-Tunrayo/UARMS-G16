#include "Fee.h"
#include "Payment.h"
#include "Transcript.h"
#include "GraduationService.h"
#include "ReportGenerator.h"
#include <iostream>
#include <vector>

using namespace std;

namespace
{
    void runFinanceAndReportingMenu()
    {
        ReportGenerator generator;

        Fee semFee(1, 1001, "2026-Sem1", "Tuition & Academic Fee", 2000.0, 1200.0);
        Payment pay(1, 1, 1001, 800.0, "MOBILE_MONEY", "TXN-1001-01");
        pay.processAgainst(semFee);

        cout << generator.renderFinancialStatus({semFee}) << "\n";
        cout << pay << "\n\n";

        Transcript t(1001, "Yaw Mensah", "BSc Computer Science");
        t.addFromAcademicData("2025-Sem1", "CS111", "Intro to CS", 3, "A");
        t.addFromAcademicData("2025-Sem2", "CS212", "Data Structures", 3, "B+");
        cout << generator.renderTranscript(t) << "\n";

        GraduationService gradService(6, 2.00, 0.00);
        vector<GraduationCandidate> candidates = {
            {1001, "Yaw Mensah", "BSc Computer Science",
             t.getCreditsEarned(), t.getCumulativeGpa(), semFee.getOutstandingBalance()},
            {1002, "Esi Asante", "BSc Computer Science", 6, 3.65, 0.0}};
        auto grads = gradService.evaluateCandidates(candidates);
        cout << generator.renderGraduatingList(grads) << "\n";
    }
} // namespace

int main()
{
    try
    {
        int choice = -1;
        while (true)
        {
            cout << "\n=== UARMS SYSTEM MENU ===\n"
                 << "1. Finance, Transcript & Graduation Workflows (Member C)\n"
                 << "2. [Hook] People & Auth Module (Member A)\n"
                 << "3. [Hook] Academics & Grades Module (Member B)\n"
                 << "0. Exit\n"
                 << "Choice: ";

            if (!(cin >> choice))
            {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Invalid input.\n";
                continue;
            }

            if (choice == 0)
                break;
            if (choice == 1)
            {
                runFinanceAndReportingMenu();
            }
            else if (choice == 2 || choice == 3)
            {
                cout << "Module hook ready—connect Member A/B entry function here.\n";
            }
            else
            {
                cout << "Invalid choice.\n";
            }
        }
    }
    catch (const exception &ex)
    {
        cerr << "Error: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}