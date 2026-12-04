// ============================================================
// Grade.cpp
// Implementation of the Grade class.
// Talks to the "grades" table (and reads "enrollments").
// ============================================================
#include "Grade.h"
#include "AuthService.h"          // A's class: tells us who may grade
#include "Enrollment.h"           // to check the enrollment exists
#include "DatabaseConnection.h"

#include <memory>       // std::unique_ptr: cleans up statements and results
#include <stdexcept>    // std::invalid_argument, std::runtime_error, std::logic_error

#include <cppconn/prepared_statement.h>  // queries with ? placeholders
#include <cppconn/resultset.h>
#include <cppconn/exception.h>           // sql::SQLException

// ------------------------------------------------------------
// Validation rules
// ------------------------------------------------------------
static const double MIN_SCORE = 0.0;
static const double MAX_SCORE = 100.0;

// The column list is the same in every SELECT, so we keep it in one place.
static const char* GRADE_COLUMNS =
    "g.grade_id, g.enrollment_id, g.score, g.letter_grade, g.graded_by, g.graded_at";

// ------------------------------------------------------------
// Helpers that touch A's classes. If A's method names are different,
// THIS IS THE ONLY PLACE you need to change.
// ------------------------------------------------------------

// Gets the user's ID. (Assumed: User::getUserId() returns int.)
static int userIdOf(const User& user)
{
    return user.getUserId();
}

// Stops the action unless the user may modify grades.
// (Assumed: AuthService::canModifyGrades(const User&) returns bool.)
// We throw std::runtime_error, which the menu can catch as std::exception.
static void requirePermission(const User& user, const std::string& action)
{
    if (!AuthService::canModifyGrades(user)) {
        throw std::runtime_error(
            "Access denied: only faculty or admin can " + action + " grades.");
    }
}

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

// Empty grade. ID 0 means "not saved in the database yet".
Grade::Grade()
    : gradeId_(0), enrollmentId_(0), score_(0.0),
      letterGrade_(""), gradedBy_(0), gradedAt_("")
{
}

// New grade. setScore() validates the score and sets the letter grade.
Grade::Grade(int enrollmentId, double score, int gradedBy)
    : gradeId_(0), enrollmentId_(0), score_(0.0),
      letterGrade_(""), gradedBy_(0), gradedAt_("")
{
    if (enrollmentId <= 0) {
        throw std::invalid_argument("Enrollment ID must be a positive number.");
    }
    if (gradedBy <= 0) {
        throw std::invalid_argument("Grader ID must be a positive number.");
    }
    enrollmentId_ = enrollmentId;
    gradedBy_     = gradedBy;
    setScore(score);
}

// ------------------------------------------------------------
// Getters: just return the private values.
// ------------------------------------------------------------
int Grade::getGradeId() const              { return gradeId_; }
int Grade::getEnrollmentId() const         { return enrollmentId_; }
double Grade::getScore() const             { return score_; }
std::string Grade::getLetterGrade() const  { return letterGrade_; }
int Grade::getGradedBy() const             { return gradedBy_; }
std::string Grade::getGradedAt() const     { return gradedAt_; }

// ------------------------------------------------------------
// setScore()
// The condition is written as "NOT (in range)" so that a NaN
// (not-a-number) value is rejected too.
// ------------------------------------------------------------
void Grade::setScore(double score)
{
    if (!(score >= MIN_SCORE && score <= MAX_SCORE)) {
        throw std::invalid_argument("Score must be between 0 and 100.");
    }
    score_       = score;
    letterGrade_ = calculateLetterGrade();   // keep the letter in step
}

// ------------------------------------------------------------
// calculateLetterGrade()
// *** PLACEHOLDER SCALE (90/80/70/60). Replace with the official
// *** grading scale before you submit, and confirm it with C.
// ------------------------------------------------------------
std::string Grade::calculateLetterGrade() const
{
    if (score_ >= 90.0) return "A";
    if (score_ >= 80.0) return "B";
    if (score_ >= 70.0) return "C";
    if (score_ >= 60.0) return "D";
    return "F";
}

// ------------------------------------------------------------
// fromResultSet (private helper)
// Turns the CURRENT row of a query result into a Grade.
// ------------------------------------------------------------
Grade Grade::fromResultSet(sql::ResultSet* rs)
{
    Grade g;
    g.gradeId_      = rs->getInt("grade_id");
    g.enrollmentId_ = rs->getInt("enrollment_id");
    g.score_        = static_cast<double>(rs->getDouble("score"));
    g.letterGrade_  = rs->getString("letter_grade");
    g.gradedBy_     = rs->getInt("graded_by");
    g.gradedAt_     = rs->getString("graded_at");
    return g;
}

// ------------------------------------------------------------
// assign()   *** WORKFLOW 2: a faculty member assigns a grade ***
//   1. role check (via A's AuthService)
//   2. the enrollment must exist and not be dropped
//   3. save the grade with who graded it and when
// ------------------------------------------------------------
bool Grade::assign(const User& user)
{
    // Step 1: role check FIRST, before touching the database.
    requirePermission(user, "assign");

    if (gradeId_ != 0) {
        throw std::logic_error("This grade is already saved. Use update().");
    }
    if (enrollmentId_ == 0) {
        throw std::logic_error("Grade is incomplete. Set the enrollment first.");
    }

    // Step 2: the enrollment must exist. Enrollment::findById throws
    // std::runtime_error if not found; we convert it to DatabaseException.
    Enrollment enrollment;
    try {
        enrollment = Enrollment::findById(enrollmentId_);
    }
    catch (const std::runtime_error& e) {
        throw DatabaseException(e.what());
    }
    if (enrollment.getStatus() == "dropped") {
        throw DatabaseException(
            "Cannot grade an enrollment that was dropped.");
    }

    // The grader recorded is the user who is really doing it,
    // not whatever ID was passed to the constructor.
    gradedBy_ = userIdOf(user);

    // Step 3: save. NOW() is the current date and time in MySQL.
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "INSERT INTO grades "
                "(enrollment_id, score, letter_grade, graded_by, graded_at) "
                "VALUES (?, ?, ?, ?, NOW())"));
        stmt->setInt(1, enrollmentId_);
        stmt->setDouble(2, score_);
        stmt->setString(3, letterGrade_);
        stmt->setInt(4, gradedBy_);

        if (stmt->executeUpdate() == 0) return false;

        // Read back the new ID and the time MySQL stored.
        std::unique_ptr<sql::PreparedStatement> readStmt(
            conn->prepareStatement(
                "SELECT grade_id, graded_at FROM grades WHERE enrollment_id = ?"));
        readStmt->setInt(1, enrollmentId_);
        std::unique_ptr<sql::ResultSet> rs(readStmt->executeQuery());
        if (rs->next()) {
            gradeId_  = rs->getInt("grade_id");
            gradedAt_ = rs->getString("graded_at");
        }
        return true;
    }
    catch (const sql::SQLException& e) {
        if (e.getErrorCode() == 1062) {   // one grade per enrollment (UNIQUE)
            throw DatabaseException(
                "This enrollment already has a grade. Use update() instead.");
        }
        if (e.getErrorCode() == 1452) {   // enrollment or grader does not exist
            throw DatabaseException(
                "Cannot assign grade: the enrollment or the grader does not exist.");
        }
        throw DatabaseException(
            std::string("Could not assign grade: ") + e.what());
    }
}

// ------------------------------------------------------------
// update()
// Changes the score (and letter grade) of an existing grade.
// Same role check as assign(). Records the new grader and time.
// ------------------------------------------------------------
bool Grade::update(const User& user)
{
    requirePermission(user, "update");

    if (gradeId_ == 0) {
        throw std::logic_error("This grade is not saved yet. Use assign().");
    }

    gradedBy_ = userIdOf(user);

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "UPDATE grades SET score = ?, letter_grade = ?, "
                "graded_by = ?, graded_at = NOW() WHERE grade_id = ?"));
        stmt->setDouble(1, score_);
        stmt->setString(2, letterGrade_);
        stmt->setInt(3, gradedBy_);
        stmt->setInt(4, gradeId_);

        if (stmt->executeUpdate() == 0) return false;

        // Read back the new time so the object matches the database.
        std::unique_ptr<sql::PreparedStatement> readStmt(
            conn->prepareStatement(
                "SELECT graded_at FROM grades WHERE grade_id = ?"));
        readStmt->setInt(1, gradeId_);
        std::unique_ptr<sql::ResultSet> rs(readStmt->executeQuery());
        if (rs->next()) gradedAt_ = rs->getString("graded_at");
        return true;
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not update grade: ") + e.what());
    }
}

// ------------------------------------------------------------
// remove()
// Deletes this grade. Same role check as assign().
// ------------------------------------------------------------
bool Grade::remove(const User& user)
{
    requirePermission(user, "delete");

    if (gradeId_ == 0) {
        throw std::logic_error("This grade is not saved, so it cannot be removed.");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement("DELETE FROM grades WHERE grade_id = ?"));
        stmt->setInt(1, gradeId_);

        bool deleted = stmt->executeUpdate() > 0;
        if (deleted) gradeId_ = 0;
        return deleted;
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not delete grade: ") + e.what());
    }
}

// ------------------------------------------------------------
// findByEnrollment() (static)
// The grade of one enrollment. Throws if it has none yet.
// ------------------------------------------------------------
Grade Grade::findByEnrollment(int enrollmentId)
{
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + GRADE_COLUMNS +
                " FROM grades g WHERE g.enrollment_id = ?"));
        stmt->setInt(1, enrollmentId);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) {
            throw std::runtime_error(
                "No grade found for enrollment " + std::to_string(enrollmentId) + ".");
        }
        return fromResultSet(rs.get());
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not find grade: ") + e.what());
    }
}

// ------------------------------------------------------------
// findByStudent() (static)
// All grades of one student. A grade has no student column, so we JOIN
// with enrollments, which knows the student.
// ------------------------------------------------------------
std::vector<Grade> Grade::findByStudent(int studentId)
{
    std::vector<Grade> result;
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + GRADE_COLUMNS +
                " FROM grades g "
                "JOIN enrollments e ON e.enrollment_id = g.enrollment_id "
                "WHERE e.student_id = ? ORDER BY g.graded_at"));
        stmt->setInt(1, studentId);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            result.push_back(fromResultSet(rs.get()));
        }
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not list grades: ") + e.what());
    }
    return result;
}