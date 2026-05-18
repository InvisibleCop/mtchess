cmake_minimum_required(VERSION 3.31)
project(mtchess)

set(CMAKE_CXX_STANDARD 23)
#set(CMAKE_CXX_FLAGS -pthread)

enable_testing()

add_executable(mtchess src/main.cpp)

find_package(Boost REQUIRED COMPONENTS thread)

target_include_directories(${PROJECT_NAME} PRIVATE ${Boost_INCLUDE_DIRS})

add_subdirectory(tests)
add_subdirectory(lib)

target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_SOURCE_DIR})
target_link_libraries(${PROJECT_NAME} PRIVATE Boost::thread)
target_link_libraries(${PROJECT_NAME} PRIVATE network_server)