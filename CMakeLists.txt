cmake_minimum_required(VERSION 3.16)
project(PhoneBook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PHONEBOOK_DEFAULT_STORAGE "file" CACHE STRING "Default storage backend (file or postgres)")

list(APPEND CMAKE_PREFIX_PATH
    "/opt/homebrew"
    "/opt/homebrew/opt/libpq"
    "/opt/homebrew/opt/postgresql@16"
    "/usr/local/opt/libpq"
)

find_package(PostgreSQL REQUIRED)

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

enable_testing()
add_executable(phonebook_tests
    tests/test_phonebook.cpp
)
target_link_libraries(phonebook_tests PRIVATE phonebook_core)
add_test(NAME phonebook_unit_tests COMMAND phonebook_tests)
