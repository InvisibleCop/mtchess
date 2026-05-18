include(FetchContent)

FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG release-1.12.1
)

# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(
        mtchess_tests
        tests.cpp
)

target_include_directories(mtchess_tests PUBLIC ${Boost_INCLUDE_DIRS})

target_include_directories(mtchess_tests PUBLIC ${PROJECT_SOURCE_DIR})

target_link_libraries(
        mtchess_tests
        network_server
        Boost::thread
        GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(mtchess_tests)