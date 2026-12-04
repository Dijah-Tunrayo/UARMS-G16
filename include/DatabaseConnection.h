// ============================================================
// DatabaseConnection.h
// The ONE shared connector to the MySQL database.
// Every class (Course, Enrollment, Grade, ...) gets the connection
// from here instead of opening its own.
// ============================================================
#pragma once   // Stops this file being included twice in the same build

#include <memory>      // std::unique_ptr: automatically cleans up the connection
#include <stdexcept>   // std::runtime_error: base class for our exception
#include <string>

// MySQL Connector/C++ (legacy JDBC-style API)
#include <cppconn/connection.h>

// ------------------------------------------------------------
// DatabaseException
// Thrown whenever something goes wrong with the database
// (can't connect, query fails, etc.). Catching this one type
// lets the menu show a friendly error message.
// ------------------------------------------------------------
class DatabaseException : public std::runtime_error {
public:
    explicit DatabaseException(const std::string& message)
        : std::runtime_error(message) {}
};

// ------------------------------------------------------------
// DatabaseConnection
// Uses the SINGLETON pattern: only one object of this class can
// exist. You get it with DatabaseConnection::getInstance().
// ------------------------------------------------------------
class DatabaseConnection {
public:
    // Returns the single shared instance (creates it the first time).
    static DatabaseConnection& getInstance();

    // Opens the connection. Reads the username and password from the
    // environment variables UARMS_DB_USER and UARMS_DB_PASSWORD so no
    // passwords are written in the code or pushed to GitHub.
    // Throws DatabaseException if it fails.
    void connect();

    // Closes the connection (safe to call even if not connected).
    void disconnect();

    // True if we currently have an open connection.
    bool isConnected() const;

    // Gives other classes the raw connection so they can run queries.
    // Connects automatically if it isn't connected yet.
    sql::Connection* getConnection();

    // Transaction helpers: used when several changes must succeed
    // together or not at all.
    void beginTransaction();  // start grouping changes
    void commit();            // save all the grouped changes
    void rollback();          // undo all the grouped changes

    // A singleton must not be copied, so we delete these.
    DatabaseConnection(const DatabaseConnection&) = delete;
    DatabaseConnection& operator=(const DatabaseConnection&) = delete;

private:
    DatabaseConnection();   // private: only getInstance() can create it
    ~DatabaseConnection();  // closes the connection automatically

    std::unique_ptr<sql::Connection> connection_;  // the open connection

    // Settings. Host and schema have defaults; user and password
    // come from environment variables.
    std::string host_;
    std::string schema_;
};