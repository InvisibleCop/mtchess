add_library(network_server network_server.cpp)

find_package(Boost REQUIRED)

target_include_directories(network_server PRIVATE ${Boost_INCLUDE_DIRS})

target_link_libraries(network_server PRIVATE game_server)