// ============================================================
// DatabaseConnection.cpp
// Implementation of the shared MySQL connector.
// ============================================================
#include "DatabaseConnection.h"

#include <cstdlib>              // getenv / _dupenv_s: read environment variables
#include <mysql_driver.h>       // gets the MySQL driver
#include <cppconn/driver.h>
#include <cppconn/exception.h>  // sql::SQLException: errors thrown by MySQL

// ------------------------------------------------------------
// Helper (only used inside this file): reads an environment variable.
// Returns "fallback" if the variable is not set.
// Windows (Visual Studio) warns that getenv() is unsafe, so on
// Windows we use the safe version _dupenv_s instead.
// ------------------------------------------------------------
static std::string readEnv(const char* name, const std::string& fallback = "")
{
#ifdef _WIN32
    char*  buffer = nullptr;
    size_t size   = 0;
    if (_dupenv_s(&buffer, &size, name) == 0 && buffer != nullptr) {
        std::string value(buffer);
        free(buffer);               // _dupenv_s allocates memory, so we free it
        return value;
    }
    return fallback;
#else
    const char* value = std::getenv(name);
    return value ? std::string(value) : fallback;
#endif
}

// ------------------------------------------------------------
// Constructor (private). Runs once, the first time getInstance()
// is called. Sets the default host and database name. These can
// be overridden by environment variables without touching the code.
// ------------------------------------------------------------
DatabaseConnection::DatabaseConnection()
    : host_(readEnv("UARMS_DB_HOST", "tcp://127.0.0.1:3306")),
      schema_(readEnv("UARMS_DB_SCHEMA", "uarms"))
{
}

// Destructor: close the connection when the program ends.
DatabaseConnection::~DatabaseConnection()
{
    disconnect();
}

// ------------------------------------------------------------
// getInstance()
// A function-local static is created only once, and C++ guarantees
// this is safe. Every caller gets a reference to the same object.
// ------------------------------------------------------------
DatabaseConnection& DatabaseConnection::getInstance()
{
    static DatabaseConnection instance;
    return instance;
}

// ------------------------------------------------------------
// connect()
// Opens the connection to MySQL using the username and password
// stored in environment variables (never written in code).
// ------------------------------------------------------------
void DatabaseConnection::connect()
{
    if (isConnected()) return;   // already connected, nothing to do

    const std::string user     = readEnv("UARMS_DB_USER");
    const std::string password = readEnv("UARMS_DB_PASSWORD");

    // If the variables are missing, give a clear message instead of
    // a confusing MySQL error.
    if (user.empty()) {
        throw DatabaseException(
            "Environment variable UARMS_DB_USER is not set.");
    }

    try {
        sql::mysql::MySQL_Driver* driver =
            sql::mysql::get_mysql_driver_instance();   // owned by the library: do NOT delete

        connection_.reset(driver->connect(host_, user, password));
        connection_->setSchema(schema_);               // choose the database to use
    }
    catch (const sql::SQLException& e) {
        connection_.reset();   // make sure we don't keep a half-open connection
        // Convert MySQL's error into OUR exception type.
        throw DatabaseException(
            std::string("Could not connect to the database: ") + e.what());
    }
}

// ------------------------------------------------------------
// disconnect()
// Closes the connection. Safe to call when not connected.
// ------------------------------------------------------------
void DatabaseConnection::disconnect()
{
    if (connection_) {
        try {
            connection_->close();
        }
        catch (...) {
            // Ignore errors while closing: we are leaving anyway.
        }
        connection_.reset();
    }
}

// ------------------------------------------------------------
// isConnected()
// True only if we have a connection and it is still open.
// ------------------------------------------------------------
bool DatabaseConnection::isConnected() const
{
    return connection_ && !connection_->isClosed();
}

// ------------------------------------------------------------
// getConnection()
// What Course, Enrollment, Grade, etc. call before running a query.
// It connects automatically if needed.
// ------------------------------------------------------------
sql::Connection* DatabaseConnection::getConnection()
{
    if (!isConnected()) {
        connect();
    }
    return connection_.get();
}

// ------------------------------------------------------------
// Transactions
// By default MySQL saves every query immediately ("auto-commit").
// beginTransaction() turns that off, so several queries are saved
// together with commit() or all undone with rollback().
// ------------------------------------------------------------
void DatabaseConnection::beginTransaction()
{
    try {
        getConnection()->setAutoCommit(false);
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not start transaction: ") + e.what());
    }
}

void DatabaseConnection::commit()
{
    try {
        sql::Connection* conn = getConnection();
        conn->commit();
        conn->setAutoCommit(true);   // go back to normal behaviour
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not commit transaction: ") + e.what());
    }
}

void DatabaseConnection::rollback()
{
    try {
        sql::Connection* conn = getConnection();
        conn->rollback();
        conn->setAutoCommit(true);
    }
    catch (const sql::SQLException& e) {
        throw DatabaseException(
            std::string("Could not roll back transaction: ") + e.what());
    }
}