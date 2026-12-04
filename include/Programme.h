// ============================================================
// Programme.h
// Represents one degree programme (e.g. "BSc Computer Science").
// Every programme belongs to exactly one Department.
// This header only DECLARES the class. The code is in Programme.cpp.
// ============================================================
#pragma once

#include <string>
#include <vector>

#include <cppconn/resultset.h>   // sql::ResultSet: one row read from the database

class Programme {
public:
    // ---------- Constructors ----------
    // Empty programme (fields are filled in later, e.g. from the database).
    Programme();

    // New programme that is not saved yet (no ID until create() runs).
    // Throws std::invalid_argument if any value is invalid.
    Programme(int departmentId,
              const std::string& name,
              const std::string& degreeType,
              int durationYears);

    // ---------- Getters ----------
    int getProgrammeId() const;               // in your UML
    int getDepartmentId() const;              // ADDED: menu needs it
    std::string getName() const;              // ADDED: menu needs to display it
    std::string getDegreeType() const;        // ADDED: menu needs to display it
    int getDurationYears() const;             // ADDED: menu needs to display it

    // ---------- Setters (with validation) ----------
    // Allowed degree types: BSc, BA, MSc, MA, PhD, Diploma, Certificate.
    // Throws std::invalid_argument if the type is not one of these.
    void setDegreeType(const std::string& type);   // in your UML

    // Must be between 1 and 8 years. Throws std::invalid_argument otherwise.
    void setDurationYears(int years);              // in your UML

    // Name must not be empty or over 100 characters.
    void setName(const std::string& name);         // ADDED: update() needs it

    // Must be a positive ID. Throws std::invalid_argument otherwise.
    void setDepartmentId(int departmentId);        // ADDED: update() needs it

    // ---------- Database operations ----------
    // Saves a NEW programme and stores the generated ID in this object.
    // Throws DatabaseException on failure (e.g. department does not exist).
    bool create();

    // Deletes this programme. Returns true if a row was deleted.
    bool remove();

    // Saves changes to an EXISTING programme. Returns true if a row changed.
    bool update();

    // All programmes offered by one department (used by Department).
    static std::vector<Programme> findByDepartment(int departmentId);

    // Finds one programme by ID. Throws std::runtime_error if not found.
    static Programme findById(int id);

private:
    // Builds a Programme from the current row of a query result.
    static Programme fromResultSet(sql::ResultSet* rs);

    // ---------- Attributes (private, as in your UML) ----------
    int         programmeId_;     // 0 means "not saved yet"
    int         departmentId_;    // which department offers it
    std::string name_;
    std::string degreeType_;
    int         durationYears_;
};