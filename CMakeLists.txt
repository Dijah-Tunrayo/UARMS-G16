# ============================================================
# CMakeLists.txt
# Tells CMake how to build the UARMS project.
# CMake reads this file and generates the Visual Studio build.
# ============================================================

# Minimum CMake version needed (Visual Studio 2019/2022 ships with newer).
cmake_minimum_required(VERSION 3.16)

# Project name. CXX = it is a C++ project.
project(UARMS_G16 LANGUAGES CXX)

# Use modern C++ (we use std::unique_ptr, std::to_string, etc.).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ------------------------------------------------------------
# 1. Find MySQL Connector/C++ (the library DatabaseConnection uses)
# ------------------------------------------------------------
# Folder where Connector/C++ is installed. Change the default if yours
# is different, or pass it when configuring:
#   -DMYSQLCPPCONN_DIR="C:/Program Files/MySQL/MySQL Connector C++ 8.0"
# set(MYSQLCPPCONN_DIR "C:/Users/user/Downloads/mysql-connector-c++-26.10.0-winx64/mysql-connector-c++-26.10.0-winx64"
#    CACHE PATH "Install folder of MySQL Connector/C++")

set(MYSQLCPPCONN_DIR "C:/Users/HOME PC/OneDrive/Desktop/CS/mysql-connector-c++-26.7.0-winx64"
    CACHE PATH "Install folder of MySQL Connector/C++")

# Folder with the headers (it contains mysql_driver.h and cppconn/).
find_path(MYSQLCPPCONN_INCLUDE_DIR
    NAMES mysql_driver.h
    HINTS "${MYSQLCPPCONN_DIR}/include"
    PATH_SUFFIXES jdbc)

# The library file (mysqlcppconn.lib on Windows).
find_library(MYSQLCPPCONN_LIBRARY
    NAMES mysqlcppconn
    HINTS "${MYSQLCPPCONN_DIR}/lib64/vs14"
          "${MYSQLCPPCONN_DIR}/lib64"
          "${MYSQLCPPCONN_DIR}/lib")

# Stop with a clear message if either one is missing.
if(NOT MYSQLCPPCONN_INCLUDE_DIR OR NOT MYSQLCPPCONN_LIBRARY)
    message(FATAL_ERROR
        "MySQL Connector/C++ not found. Install it, then set "
        "-DMYSQLCPPCONN_DIR=<install folder> when configuring CMake.")
endif()

# ------------------------------------------------------------
# 2. Collect the source files
# ------------------------------------------------------------
# Takes every .cpp under src/ (A's, B's and C's files, plus main.cpp).
# Re-run CMake (Project > Configure Cache) after adding a new file.
file(GLOB_RECURSE UARMS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/*.cpp")

# ------------------------------------------------------------
# 3. Create the program
# ------------------------------------------------------------
add_executable(uarms ${UARMS_SOURCES})

# Where the compiler looks for #include "Course.h" and the MySQL headers.
target_include_directories(uarms PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/src"
    "${MYSQLCPPCONN_INCLUDE_DIR}")

# Link the MySQL library into the program.
target_link_libraries(uarms PRIVATE "${MYSQLCPPCONN_LIBRARY}")

# Visual Studio: silence the "unsafe function" warnings.
if(MSVC)
    target_compile_definitions(uarms PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# ------------------------------------------------------------
# 4. Windows only: copy the MySQL DLL next to the .exe
# ------------------------------------------------------------
# Without it the program starts and then fails with "DLL not found".
if(WIN32)
    file(GLOB MYSQLCPPCONN_DLLS
        "${MYSQLCPPCONN_DIR}/lib64/mysqlcppconn*.dll"
        "${MYSQLCPPCONN_DIR}/lib64/vs14/mysqlcppconn*.dll"
        "${MYSQLCPPCONN_DIR}/lib64/libcrypto*.dll"
        "${MYSQLCPPCONN_DIR}/lib64/libssl*.dll")
    foreach(dll ${MYSQLCPPCONN_DLLS})
        add_custom_command(TARGET uarms POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${dll}" "$<TARGET_FILE_DIR:uarms>")
    endforeach()
endif()