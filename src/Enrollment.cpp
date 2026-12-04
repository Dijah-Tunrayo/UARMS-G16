// ============================================================
// Enrollment.cpp
// Implementation of the Enrollment class.
// Talks to the "enrollments" table (and reads "courses" and "grades"
// to run the checks).
// ============================================================
#include "Enrollment.h"
#include "Course.h"                 // enroll() must check the course is active
#include "DatabaseConnection.h"

#include <algorithm>    // std::find
#include <memory>       // std::unique_ptr: cleans up statements and results
#include <stdexcept>    // std::invalid_argument, std::runtime_error, std::logic_error

#include <cppconn/prepared_statement.h>  // queries with ? placeholders
#include <cppconn/resultset.h>
#include <cppconn/exception.h>           // sql::SQLException

// ------------------------------------------------------------
// Validation rules (kept in one place so they are easy to change)
// ------------------------------------------------------------
static const std::size_t MAX_SEMESTER_LENGTH = 20;

static const std::vector<std::string> ALLOWED_STATUSES = {
    "enrolled", "dropped", "completed"
};

// The column list is the same in every SELECT, so we keep it in one place.
static const char* ENROLLMENT_COLUMNS =
    "enrollment_id, student_id, course_id, semester, enrollment_date, status";

// ------------------------------------------------------------
// Helper (only used inside this file): undo a transaction without
// letting a second error hide the first one.
// ------------------------------------------------------------
static void rollbackQuietly()
{
    try {
        DatabaseConnection::getInstance().rollback();
    }
    catch (...) {
        // Ignore: we are already handling a bigger error.
    }
}

// ------------------------------------------------------------
// Constructors
// ------------------------------------------------------------

// Empty enrollment. ID 0 means "not saved in the database yet".
Enrollment::Enrollment()
    : enrollmentId_(0), studentId_(0), courseId_(0),
      semester_(""), enrollmentDate_(""), status_("enrolled")
{
}

// New enrollment. The date stays empty until enroll() saves it.
Enrollment::Enrollment(int studentId, int courseId, const std::string& semester)
    : enrollmentId_(0), studentId_(0), courseId_(0),
      semester_(""), enrollmentDate_(""), status_("enrolled")
{
    if (studentId <= 0) {
        throw std::invalid_argument("Student ID must be a positive number.");
    }
    if (courseId <= 0) {
        throw std::invalid_argument("Course ID must be a positive number.");
    }
    studentId_ = studentId;
    courseId_  = courseId;
    setSemester(semester);   // runs the semester validation
}

// ------------------------------------------------------------
// Getters: just return the private values.
// ------------------------------------------------------------
int Enrollment::getEnrollmentId() const            { return enrollmentId_; }
int Enrollment::getStudentId() const               { return studentId_; }
int Enrollment::getCourseId() const                { return courseId_; }
std::string Enrollment::getSemester() const        { return semester_; }
std::string Enrollment::getEnrollmentDate() const  { return enrollmentDate_; }
std::string Enrollment::getStatus() const          { return status_; }

// ------------------------------------------------------------
// Setter with validation
// ------------------------------------------------------------
void Enrollment::setSemester(const std::string& semester)
{
    if (semester.empty()) {
        throw std::invalid_argument("Semester cannot be empty.");
    }
    if (semester.size() > MAX_SEMESTER_LENGTH) {
        throw std::invalid_argument(
            "Semester cannot be longer than 20 characters.");
    }
    semester_ = semester;
}

// ------------------------------------------------------------
// fromResultSet (private helper)
// Turns the CURRENT row of a query result into an Enrollment.
// A DATE column is read as text, e.g. "2025-09-01".
// ------------------------------------------------------------
Enrollment Enrollment::fromResultSet(sql::ResultSet* rs)
{
    Enrollment e;
    e.enrollmentId_   = rs->getInt("enrollment_id");
    e.studentId_      = rs->getInt("student_id");
    e.courseId_       = rs->getInt("course_id");
    e.semester_       = rs->getString("semester");
    e.enrollmentDate_ = rs->getString("enrollment_date");
    e.status_         = rs->getString("status");
    return e;
}

// ------------------------------------------------------------
// isDuplicate()
// True if this student already has an ACTIVE registration for this
// course in this semester. A dropped one does not count.
// ------------------------------------------------------------
bool Enrollment::isDuplicate() const
{
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "SELECT COUNT(*) AS total FROM enrollments "
                "WHERE student_id = ? AND course_id = ? AND semester = ? "
                "AND status <> 'dropped'"));
        stmt->setInt(1, studentId_);
        stmt->setInt(2, courseId_);
        stmt->setString(3, semester_);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        return rs->next() && rs->getInt("total") > 0;
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not check for duplicate enrollment: ") + e.what());
    }
}

// ------------------------------------------------------------
// enroll()   *** WORKFLOW 1: a student registers for a course ***
//   1. the course must exist and be active
//   2. the student must not already be enrolled this semester
//   3. insert the enrollment ("enrolled", today's date)
// Steps 2 and 3 run inside a TRANSACTION so two registrations at the
// same moment cannot both get through.
// ------------------------------------------------------------
bool Enrollment::enroll()
{
    if (enrollmentId_ != 0) {
        throw std::logic_error("This enrollment is already saved.");
    }
    if (studentId_ == 0 || courseId_ == 0 || semester_.empty()) {
        throw std::logic_error("Enrollment is incomplete. Fill in all fields first.");
    }

    // ----- Check 1: course exists and is active -----
    // Course::findById throws std::runtime_error if it is not found.
    // We convert that into a DatabaseException so the menu only has
    // one error type to catch.
    Course course;
    try {
        course = Course::findById(courseId_);
    }
    catch (const std::runtime_error& e) {
        throw DatabaseException(e.what());
    }
    if (!course.getIsActive()) {
        throw DatabaseException(
            "Course " + course.getCourseCode() +
            " is not active, so students cannot register for it.");
    }

    // ----- Check 2: not already enrolled (quick check, clear message) -----
    if (isDuplicate()) {
        throw DatabaseException(
            "The student is already enrolled in this course for " + semester_ + ".");
    }

    // ----- Step 3: save, inside a transaction -----
    DatabaseConnection& db = DatabaseConnection::getInstance();
    db.beginTransaction();
    try {
        sql::Connection* conn = db.getConnection();
        int newId = 0;

        // Is there already a row for this student, course and semester?
        // FOR UPDATE locks it so nobody else changes it until we finish.
        std::unique_ptr<sql::PreparedStatement> findStmt(
            conn->prepareStatement(
                "SELECT enrollment_id, status FROM enrollments "
                "WHERE student_id = ? AND course_id = ? AND semester = ? "
                "FOR UPDATE"));
        findStmt->setInt(1, studentId_);
        findStmt->setInt(2, courseId_);
        findStmt->setString(3, semester_);
        std::unique_ptr<sql::ResultSet> found(findStmt->executeQuery());

        if (found->next()) {
            // A row exists. If it is still active, we lost a race: refuse.
            if (found->getString("status") != "dropped") {
                throw DatabaseException(
                    "The student is already enrolled in this course for "
                    + semester_ + ".");
            }
            // The student dropped earlier and is registering again.
            // The UNIQUE rule allows only ONE row per student/course/semester,
            // so we reuse the dropped row instead of inserting a new one.
            newId = found->getInt("enrollment_id");
            std::unique_ptr<sql::PreparedStatement> reStmt(
                conn->prepareStatement(
                    "UPDATE enrollments SET status = 'enrolled', "
                    "enrollment_date = CURDATE() WHERE enrollment_id = ?"));
            reStmt->setInt(1, newId);
            reStmt->executeUpdate();
        }
        else {
            // Brand-new registration. CURDATE() is today's date in MySQL.
            std::unique_ptr<sql::PreparedStatement> insStmt(
                conn->prepareStatement(
                    "INSERT INTO enrollments "
                    "(student_id, course_id, semester, enrollment_date, status) "
                    "VALUES (?, ?, ?, CURDATE(), 'enrolled')"));
            insStmt->setInt(1, studentId_);
            insStmt->setInt(2, courseId_);
            insStmt->setString(3, semester_);
            insStmt->executeUpdate();

            std::unique_ptr<sql::PreparedStatement> idStmt(
                conn->prepareStatement("SELECT LAST_INSERT_ID() AS id"));
            std::unique_ptr<sql::ResultSet> idRs(idStmt->executeQuery());
            if (idRs->next()) newId = idRs->getInt("id");
        }

        // Read back the date MySQL stored so the object matches the database.
        std::unique_ptr<sql::PreparedStatement> dateStmt(
            conn->prepareStatement(
                "SELECT enrollment_date FROM enrollments WHERE enrollment_id = ?"));
        dateStmt->setInt(1, newId);
        std::unique_ptr<sql::ResultSet> dateRs(dateStmt->executeQuery());
        std::string savedDate;
        if (dateRs->next()) savedDate = dateRs->getString("enrollment_date");

        db.commit();   // make everything permanent

        // Update the object only AFTER the commit succeeded.
        enrollmentId_   = newId;
        enrollmentDate_ = savedDate;
        status_          = "enrolled";
        return true;
    }
    catch (const sql::SQLException& e) {
        rollbackQuietly();
        if (e.getErrorCode() == 1062) {     // duplicate (UNIQUE rule)
            throw DatabaseException(
                "The student is already enrolled in this course for "
                + semester_ + ".");
        }
        if (e.getErrorCode() == 1452) {     // student or course does not exist
            throw DatabaseException(
                "Cannot enroll: the student or the course does not exist.");
        }
        throw DatabaseException(
            std::string("Could not enroll student: ") + e.what());
    }
    catch (...) {
        rollbackQuietly();   // any other error: undo, then pass it on
        throw;
    }
}

// ------------------------------------------------------------
// findById() (static)
// ------------------------------------------------------------
Enrollment Enrollment::findById(int id)
{
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + ENROLLMENT_COLUMNS +
                " FROM enrollments WHERE enrollment_id = ?"));
        stmt->setInt(1, id);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (!rs->next()) {
            throw std::runtime_error(
                "Enrollment with ID " + std::to_string(id) + " was not found.");
        }
        return fromResultSet(rs.get());
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not find enrollment: ") + e.what());
    }
}

// ------------------------------------------------------------
// findByStudent() (static)
// Every enrollment of one student in one semester.
// ------------------------------------------------------------
std::vector<Enrollment> Enrollment::findByStudent(int studentId,
                                                  const std::string& semester)
{
    std::vector<Enrollment> result;
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + ENROLLMENT_COLUMNS +
                " FROM enrollments WHERE student_id = ? AND semester = ? "
                "ORDER BY enrollment_id"));
        stmt->setInt(1, studentId);
        stmt->setString(2, semester);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            result.push_back(fromResultSet(rs.get()));
        }
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not list enrollments: ") + e.what());
    }
    return result;
}

// ------------------------------------------------------------
// findByCourse() (static)
// One page of the enrollments for a course. page 1 = first page.
// ------------------------------------------------------------
std::vector<Enrollment> Enrollment::findByCourse(int courseId,
                                                 int page,
                                                 int pageSize)
{
    if (page < 1 || pageSize < 1) {
        throw std::invalid_argument("page and pageSize must be 1 or more.");
    }

    std::vector<Enrollment> result;
    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                std::string("SELECT ") + ENROLLMENT_COLUMNS +
                " FROM enrollments WHERE course_id = ? "
                "ORDER BY enrollment_id LIMIT ? OFFSET ?"));
        stmt->setInt(1, courseId);
        stmt->setInt(2, pageSize);
        stmt->setInt(3, (page - 1) * pageSize);

        std::unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        while (rs->next()) {
            result.push_back(fromResultSet(rs.get()));
        }
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not list enrollments: ") + e.what());
    }
    return result;
}

// ------------------------------------------------------------
// updateStatus()
// Changes the status to "enrolled", "dropped" or "completed".
// ------------------------------------------------------------
bool Enrollment::updateStatus(const std::string& status)
{
    if (std::find(ALLOWED_STATUSES.begin(), ALLOWED_STATUSES.end(), status)
        == ALLOWED_STATUSES.end()) {
        throw std::invalid_argument(
            "Invalid status. Allowed: enrolled, dropped, completed.");
    }
    if (enrollmentId_ == 0) {
        throw std::logic_error("This enrollment is not saved yet. Use enroll().");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "UPDATE enrollments SET status = ? WHERE enrollment_id = ?"));
        stmt->setString(1, status);
        stmt->setInt(2, enrollmentId_);
        stmt->executeUpdate();

        status_ = status;   // keep the object in step with the database
        return true;
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not update enrollment status: ") + e.what());
    }
}

// ------------------------------------------------------------
// drop()
// The student leaves the course. The record is KEPT with status
// "dropped" so academic history is preserved.
// ------------------------------------------------------------
bool Enrollment::drop()
{
    return updateStatus("dropped");
}

// ------------------------------------------------------------
// remove()
// Really deletes the record. Refused if a grade exists for it,
// because a grade cannot exist without its enrollment.
// ------------------------------------------------------------
bool Enrollment::remove()
{
    if (enrollmentId_ == 0) {
        throw std::logic_error("This enrollment is not saved, so it cannot be removed.");
    }

    try {
        sql::Connection* conn = DatabaseConnection::getInstance().getConnection();

        // Is there a grade for this enrollment?
        std::unique_ptr<sql::PreparedStatement> checkStmt(
            conn->prepareStatement(
                "SELECT COUNT(*) AS total FROM grades WHERE enrollment_id = ?"));
        checkStmt->setInt(1, enrollmentId_);
        std::unique_ptr<sql::ResultSet> rs(checkStmt->executeQuery());
        if (rs->next() && rs->getInt("total") > 0) {
            throw DatabaseException(
                "Cannot delete an enrollment that has a grade. Use drop() instead.");
        }

        std::unique_ptr<sql::PreparedStatement> stmt(
            conn->prepareStatement(
                "DELETE FROM enrollments WHERE enrollment_id = ?"));
        stmt->setInt(1, enrollmentId_);

        bool deleted = stmt->executeUpdate() > 0;
        if (deleted) enrollmentId_ = 0;
        return deleted;
    }
    catch (const sql::SQLException& e) {
        if (e.getErrorCode() == 1451) {   // a grade appeared in the meantime
            throw DatabaseException(
                "Cannot delete an enrollment that has a grade. Use drop() instead.");
        }
        throw DatabaseException(
            std::string("Could not delete enrollment: ") + e.what());
    }
}