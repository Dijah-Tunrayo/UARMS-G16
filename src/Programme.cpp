// ============================================================
// Programme.cpp
// Implementation of the Programme class.
// Talks to the "programmes" table in the database.
// ============================================================
#include "Programme.h"
#include "DatabaseConnection.h"

#include <algorithm>    // std::find: checks if a value is in a list
#include <memory>       // std::unique_ptr: cleans up statements and results
#include <stdexcept>    // std::invalid_argument, std::runtime_error, std::logic_error

#include <cppconn/prepared_statement.h>  // queries with ? placeholders
#include <cppconn/resultset.h>
#include <cppconn/exception.h>           // sql::SQLException

// ------------------------------------------------------------
// Validation rules (kept in one place so they are easy to change)
// ------------------------------------------------------------
static const std::size_t MAX_NAME_LENGTH = 100;   // matches VARCHAR(100)
static const int MIN_DURATION_YEARS = 1;
static const int MAX_DURATION_YEARS = 8;

// The only degree types we accept.
static const std::vector<std::string> ALLOWED_DEGREE_TYPES = {
    "BSc", "BA", "MSc", "MA", "PhD", "Diploma", "Certificate"
};

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

// Empty programme. ID 0 means "not saved in the database yet".
Programme::Programme()
    : programmeId_(0), departmentId_(0), name_(""),
      degreeType_(""), durationYears_(0)
{
}

// New programme. We call the setters so the validation runs
// even when the object is created.
Programme::Programme(int departmentId,
                     const std::string& name,
                     const std::string& degreeType,
                     int durationYears)
    : programmeId_(0), departmentId_(0), name_(""),
      degreeType_(""), durationYears_(0)
{
    setDepartmentId(departmentId);
    setName(name);
    setDegreeType(degreeType);
    setDurationYears(durationYears);
}

// ------------------------------------------------------------
// Getters: just return the private values.
// ------------------------------------------------------------
int Programme::getProgrammeId() const           { return programmeId_; }
int Programme::getDepartmentId() const          { return departmentId_; }
std::string Programme::getName() const          { return name_; }
std::string Programme::getDegreeType() const    { return degreeType_; }
int Programme::getDurationYears() const         { return durationYears_; }

// ------------------------------------------------------------
// Setters with validation
// ------------------------------------------------------------
void Programme::setDepartmentId(int departmentId)
{
    if (departmentId <= 0) {
        throw std::invalid_argument("Department ID must be a positive number.");
    }
    departmentId_ = departmentId;
}

void Programme::setName(const std::string& name)
{
    if (name.empty()) {
        throw std::invalid_argument("Programme name cannot be empty.");
    }
    if (name.size() > MAX_NAME_LENGTH) {
        throw std::invalid_argument(
            "Programme name cannot be longer than 100 characters.");
    }
    name_ = name;
}

void Programme::setDegreeType(const std::string& type)
{
    // std::find looks for 'type' in the allowed list.
    // If it reaches end(), the type was not found.
    if (std::find(ALLOWED_DEGREE_TYPES.begin(),
                  ALLOWED_DEGREE_TYPES.end(), type) == ALLOWED_DEGREE_TYPES.end()) {
        throw std::invalid_argument(
            "Invalid degree type. Allowed: BSc, BA, MSc, MA, PhD, Diploma, Certificate.");
    }
    degreeType_ = type;
}

void Programme::setDurationYears(int years)
{
    if (years < MIN_DURATION_YEARS || years > MAX_DURATION_YEARS) {
        throw std::invalid_argument(
            "Duration must be between 1 and 8 years.");
    }
    durationYears_ = years;
}

// ------------------------------------------------------------
// fromResultSet (private helper)
// Turns the CURRENT row of a query result into a Programme.
// We write straight into the private fields (allowed, because this
// is a member function) since the database data is already valid.
// ------------------------------------------------------------
Programme Programme::fromResultSet(sql::ResultSet* rs)
{
    Programme p;
    p.programmeId_   = rs->getInt("programme_id");
    p.departmentId_  = rs->getInt("department_id");
    p.name_          = rs->getString("name");
    p.degreeType_    = rs->getString("degree_type");
    p.durationYears_ = rs->getInt("duration_years");
    return p;
}

// ------------------------------------------------------------
// create()
// Inserts this programme as a new row and stores the new ID.
// ------------------------------------------------------------
bool Programme::create()
{
    // Protect against saving the same object twice.
    if (programmeId_ != 0) {
        throw std::logic_error("This programme is already saved. Use update().");
    }
    // An empty Programme() has no values yet, so it can't be saved.
    if (departmentId_ == 0 || name_.empty()
        || degreeType_.empty() || durationYears_ == 0) {
        throw std::logic_error("Programme is incomplete. Fill in all fields first.");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "INSERT INTO programmes "
                "(department_id, name, degree_type, duration_years) "
                "VALUES (?, ?, ?, ?)"));
        stmt->setInt(1, departmentId_);
        stmt->setString(2, name_);
        stmt->setString(3, degreeType_);
        stmt->setInt(4, durationYears_);

        if (stmt->executeUpdate() == 0) return false;

        // Ask MySQL which ID it just generated for the new row.
        std::unique_ptr<sql::PreparedStatement> idStmt(
            conn->prepareStatement("SELECT LAST_INSERT_ID() AS id"));
        std::unique_ptr<sql::ResultSet> rs(idStmt->executeQuery());
        if (rs->next()) {
            programmeId_ = rs->getInt("id");
        }
        return true;
    }
    catch (const sql::SQLException& e) {
        // 1452 = foreign key error: the department does not exist
        if (e.getErrorCode() == 1452) {
            throw DatabaseException(
                "Cannot create programme: department "
                + std::to_string(departmentId_) + " does not exist.");
        }
        throw DatabaseException(
            std::string("Could not create programme: ") + e.what());
    }
}

// ------------------------------------------------------------
// remove()
// Deletes this programme from the database.
// ------------------------------------------------------------
bool Programme::remove()
{
    if (programmeId_ == 0) {
        throw std::logic_error("This programme is not saved, so it cannot be removed.");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "DELETE FROM programmes WHERE programme_id = ?"));
        stmt->setInt(1, programmeId_);

        bool deleted = stmt->executeUpdate() > 0;
        if (deleted) programmeId_ = 0;   // it no longer exists in the database
        return deleted;
    }
    catch (const sql::SQLException& e) {
        // 1451 = foreign key error: something else still points to it
        if (e.getErrorCode() == 1451) {
            throw DatabaseException(
                "Cannot delete this programme: other records still depend on it.");
        }
        throw DatabaseException(
            std::string("Could not delete programme: ") + e.what());
    }
}

// ------------------------------------------------------------
// update()
// Saves the current values of an existing programme.
// ------------------------------------------------------------
bool Programme::update()
{
    if (programmeId_ == 0) {
        throw std::logic_error("This programme is not saved yet. Use create().");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "UPDATE programmes "
                "SET department_id = ?, name = ?, degree_type = ?, duration_years = ? "
                "WHERE programme_id = ?"));
        stmt->setInt(1, departmentId_);
        stmt->setString(2, name_);
        stmt->setString(3, degreeType_);
        stmt->setInt(4, durationYears_);
        stmt->setInt(5, programmeId_);

        return stmt->executeUpdate() > 0;   // true if a row was changed
    }
    catch (const sql::SQLException& e) {
        if (e.getErrorCode() == 1452) {
            throw DatabaseException(
                "Cannot update programme: department "
                + std::to_string(departmentId_) + " does not exist.");
        }
        throw DatabaseException(
            std::string("Could not update programme: ") + e.what());
    }
}

// ------------------------------------------------------------
// findByDepartment() (static)
// Returns every programme offered by one department, sorted by name.
// Department::getProgrammes() calls this.
// ------------------------------------------------------------
std::vector<Programme> Programme::findByDepartment(int departmentId)
{
    std::vector<Programme> result;
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT programme_id, department_id, name, degree_type, duration_years "
                "FROM programmes WHERE department_id = ? ORDER BY name"));
        stmt->setInt(1, departmentId);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {                       // loop through every row
            result.push_back(fromResultSet(rs.get()));
        }
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not list programmes: ") + e.what());
    }
    return result;
}

// ------------------------------------------------------------
// findById() (static)
// Looks up one programme. Throws if it does not exist.
// ------------------------------------------------------------
Programme Programme::findById(int id)
{
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT programme_id, department_id, name, degree_type, duration_years "
                "FROM programmes WHERE programme_id = ?"));
        stmt->setInt(1, id);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) {
            throw std::runtime_error(
                "Programme with ID " + std::to_string(id) + " was not found.");
        }
        return fromResultSet(rs.get());
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not find programme: ") + e.what());
    }
}