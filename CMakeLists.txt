cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optional compile-time default storage selection (file or postgres)
set(PHONEBOOK_DEFAULT_STORAGE "file" CACHE STRING "Default storage backend (file or postgres)")

# Helpful search paths on macOS Homebrew without affecting Linux/Windows
list(APPEND CMAKE_PREFIX_PATH
    "/opt/homebrew"
    "/opt/homebrew/opt/qtbase"
    "/opt/homebrew/opt/libpq"
    "/opt/homebrew/opt/postgresql@16"
    "/usr/local/opt/libpq"
)

find_package(PostgreSQL REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_library(phonebook_core STATIC
    src/model/Date.cpp
    src/model/PhoneNumber.cpp
    src/model/Contact.cpp
    src/validation/Validator.cpp
    src/storage/FileStorage.cpp
    src/storage/PostgresStorage.cpp
    src/core/PhoneBook.cpp
    src/config/AppConfig.cpp
)

target_include_directories(phonebook_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${PostgreSQL_INCLUDE_DIRS}
)

target_link_libraries(phonebook_core PUBLIC
    ${PostgreSQL_LIBRARIES}
)

if(PHONEBOOK_DEFAULT_STORAGE STREQUAL "postgres")
    target_compile_definitions(phonebook_core PUBLIC PHONEBOOK_DEFAULT_STORAGE_POSTGRES=1)
endif()

add_executable(phonebook_console
    src/ui/ConsoleUI.cpp
    src/main_console.cpp
)
target_link_libraries(phonebook_console PRIVATE phonebook_core)

add_executable(phonebook_qt
    src/ui/ContactDialog.h
    src/ui/ContactDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/main_qt.cpp
)
set_target_properties(phonebook_qt PROPERTIES AUTOMOC ON)
target_link_libraries(phonebook_qt PRIVATE
    phonebook_core
    Qt6::Widgets
)

enable_testing()
add_executable(phonebook_tests
    tests/test_phonebook.cpp
)
target_link_libraries(phonebook_tests PRIVATE phonebook_core)
add_test(NAME phonebook_unit_tests COMMAND phonebook_tests)

add_executable(phonebook_pg_tests
    tests/test_postgres.cpp
)
target_link_libraries(phonebook_pg_tests PRIVATE phonebook_core)
add_test(NAME phonebook_postgres_tests COMMAND phonebook_pg_tests)
