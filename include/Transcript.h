#pragma once
#include "Enrollment.h"
#include "Grade.h"
#include "DatabaseConnection.h"
#include <string>
#include <vector>
#include <iostream>

struct TranscriptEntry
{
    std::string semester;
    std::string courseCode;
    std::string courseTitle;
    int credits = 0;
    std::string letterGrade;
    double gradePoints = 0.0;
};

class Transcript
{
private:
    int studentId_;
    std::string studentName_;
    std::string programmeName_;
    std::vector<TranscriptEntry> entries_;
    double cumulativeGpa_;
    int creditsAttempted_;
    int creditsEarned_;

public:
    Transcript(int studentId, const std::string &studentName,
               const std::string &programmeName = "");

    void addEntry(const TranscriptEntry &entry);
    void addFromAcademicData(const std::string &semester,
                             const std::string &courseCode,
                             const std::string &courseTitle,
                             int credits,
                             const std::string &letterGrade);
    void loadFromDatabase(DatabaseConnection &db);
    void recalculateGpa();

    int getStudentId() const;
    std::string getStudentName() const;
    std::string getProgrammeName() const;
    const std::vector<TranscriptEntry> &getEntries() const;
    double getCumulativeGpa() const;
    int getCreditsAttempted() const;
    int getCreditsEarned() const;

    static double letterToPoints(const std::string &letterGrade);
    std::string toString() const;
    friend std::ostream &operator<<(std::ostream &os, const Transcript &t);
};