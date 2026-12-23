cmake_minimum_required(VERSION 3.21)

project(SmartParkingManagementSystem
    VERSION 2.0.0
    DESCRIPTION "DSA-based smart parking manager with Qt 6 and SQLite"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets Sql Charts Network)

add_executable(smart_parking WIN32
    src/main.cpp
    src/ParkingSystem.cpp
    src/DSA/RegistrationHashTable.cpp
    src/DSA/ParkingGraph.cpp
    src/Database/ParkingDatabase.cpp
    src/GUI/MainWindow.cpp
    src/Web/LocalWebServer.cpp
    include/ParkingSystem.h
    include/DSA/RegistrationHashTable.h
    include/DSA/ParkingGraph.h
    include/Database/ParkingDatabase.h
    include/GUI/MainWindow.h
    include/Web/LocalWebServer.h
    resources/web.qrc
)

target_include_directories(smart_parking PRIVATE include)
target_link_libraries(smart_parking PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Qt6::Charts
    Qt6::Network
)

if(MSVC)
    target_compile_options(smart_parking PRIVATE /W4 /permissive-)
else()
    target_compile_options(smart_parking PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(parking_tests
        tests/test_parking.cpp
        src/ParkingSystem.cpp
        src/DSA/RegistrationHashTable.cpp
        src/DSA/ParkingGraph.cpp
        include/ParkingSystem.h
        include/DSA/RegistrationHashTable.h
        include/DSA/ParkingGraph.h
    )
    target_include_directories(parking_tests PRIVATE include)
    if(MSVC)
        target_compile_options(parking_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(parking_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME parking_dsa_tests COMMAND parking_tests)
    set_tests_properties(parking_dsa_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

    add_executable(database_tests
        tests/test_database.cpp
        src/ParkingSystem.cpp
        src/DSA/RegistrationHashTable.cpp
        src/DSA/ParkingGraph.cpp
        src/Database/ParkingDatabase.cpp
        include/ParkingSystem.h
        include/DSA/RegistrationHashTable.h
        include/DSA/ParkingGraph.h
        include/Database/ParkingDatabase.h
    )
    target_include_directories(database_tests PRIVATE include)
    target_link_libraries(database_tests PRIVATE Qt6::Core Qt6::Sql)
    if(MSVC)
        target_compile_options(database_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(database_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME parking_database_tests COMMAND database_tests)
    set_tests_properties(parking_database_tests PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()
