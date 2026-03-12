cmake_minimum_required(VERSION 3.31)
project(mtchess)

set(CMAKE_CXX_STANDARD 23)
#set(CMAKE_CXX_FLAGS -pthread)

add_subdirectory(lib)

enable_testing()
add_subdirectory(tests)

add_executable(mtchess main.cpp)

target_link_libraries(${PROJECT_NAME} PRIVATE game board)
target_include_directories(${PROJECT_NAME} PUBLIC ${PROJECT_SOURCE_DIR})
