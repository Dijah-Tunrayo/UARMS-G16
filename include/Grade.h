// ============================================================
// Grade.h
// Represents the grade for ONE enrollment (one student, one course,
// one semester). An enrollment has at most one grade.
// Creating, changing or deleting a grade needs a User who is allowed
// to (faculty or admin), checked through A's AuthService.
// This header only DECLARES the class. The code is in Grade.cpp.
// ============================================================
#pragma once

#include <string>
#include <vector>

#include <cppconn/resultset.h>   // sql::ResultSet: one row read from the database

#include "User.h"   // A's class: the person trying to assign the grade

class Grade {
public:
    // ---------- Constructors ----------
    // Empty grade (fields are filled in later, e.g. from the database).
    Grade();

    // New grade that is not saved yet (no ID until assign() runs).
    // The letter grade is worked out automatically from the score.
    // Throws std::invalid_argument if any value is invalid.
    Grade(int enrollmentId, double score, int gradedBy);

    // ---------- Getters ----------
    int getGradeId() const;                  // in your UML
    int getEnrollmentId() const;             // ADDED: menu needs it
    double getScore() const;                 // ADDED: menu needs to display it
    std::string getLetterGrade() const;      // ADDED: menu needs to display it
    int getGradedBy() const;                 // ADDED: shows who graded it
    std::string getGradedAt() const;         // ADDED: "YYYY-MM-DD HH:MM:SS"

    // ---------- Setter (with validation) ----------
    // Score must be between 0 and 100. Also updates the letter grade.
    // Throws std::invalid_argument otherwise.
    void setScore(double score);             // in your UML

    // Works out the letter grade from the score (A, B, C, D or F).
    // NOTE: the scale is a PLACEHOLDER. Replace it with the official one.
    std::string calculateLetterGrade() const;

    // ---------- Workflow 2: a faculty member assigns a grade ----------
    // 1. checks the user may grade (faculty/admin), else throws,
    // 2. checks the enrollment exists and is not dropped,
    // 3. saves the grade, recording who graded it and when.
    // Throws if this enrollment already has a grade (use update()).
    bool assign(const User& user);

    // Changes an EXISTING grade. Goes through the same role check.
    bool update(const User& user);

    // Deletes this grade. Goes through the same role check.
    bool remove(const User& user);

    // ---------- Finders ----------
    // The grade of one enrollment. Throws std::runtime_error if none.
    static Grade findByEnrollment(int enrollmentId);

    // All grades of one student (students use this to view their own).
    static std::vector<Grade> findByStudent(int studentId);

private:
    static Grade fromResultSet(sql::ResultSet* rs);

    // ---------- Attributes (private, as in your UML) ----------
    int         gradeId_;         // 0 means "not saved yet"
    int         enrollmentId_;
    double      score_;
    std::string letterGrade_;
    int         gradedBy_;        // ID of the user who graded it
    std::string gradedAt_;        // set by the database, empty until saved
};