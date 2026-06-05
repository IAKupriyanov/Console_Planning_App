cmake_minimum_required(VERSION 3.14...3.25)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
project(ConsoleJira VERSION 1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/utf-8>")

include(FetchContent)

FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.2/json.hpp
    DOWNLOAD_NO_EXTRACT TRUE
)
FetchContent_MakeAvailable(json)

file(MAKE_DIRECTORY "${json_BINARY_DIR}/nlohmann")
file(COPY "${json_SOURCE_DIR}/json.hpp" DESTINATION "${json_BINARY_DIR}/nlohmann")

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE ${json_BINARY_DIR})

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

add_library(core_logic STATIC src/Models.cpp src/ScheduleManager.cpp src/timeAnalyzer.cpp)
target_include_directories(core_logic PUBLIC include)
target_link_libraries(core_logic PUBLIC nlohmann_json)

add_executable(jira_app src/main.cpp)
target_link_libraries(jira_app PRIVATE core_logic)

enable_testing()
add_executable(unit_tests tests/test_main.cpp)
target_link_libraries(unit_tests PRIVATE core_logic doctest::doctest)
add_test(NAME AllUnitTests COMMAND unit_tests)