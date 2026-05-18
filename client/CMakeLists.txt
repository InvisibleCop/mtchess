cmake_minimum_required(VERSION 3.31)
project(mtchess_client)

set(CMAKE_PREFIX_PATH "C:/Qt/Qt-6.11.0")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        Test
        REQUIRED)

find_package(Boost REQUIRED COMPONENTS thread)

add_executable(mtchess_client
        clickable_label.cpp clickable_label.hpp
        chessboard.cpp chessboard.hpp
        clock.cpp clock.hpp
        network_client.cpp network_client.hpp
        main.cpp)

target_include_directories(mtchess_client PRIVATE ${Boost_INCLUDE_DIRS})

target_include_directories(mtchess_client PRIVATE ${PROJECT_SOURCE_DIR})

target_link_libraries(mtchess_client
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Boost::thread
)

add_executable(tests
        clickable_label.cpp clickable_label.hpp
        chessboard.cpp chessboard.hpp
        clock.cpp clock.hpp
        network_client.cpp network_client.hpp)

target_sources(tests PRIVATE test.cpp)

target_include_directories(tests PRIVATE ${Boost_INCLUDE_DIRS})

target_include_directories(tests PRIVATE ${PROJECT_SOURCE_DIR})

target_link_libraries(tests
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Test
        Boost::thread
)

if (WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(DEBUG_SUFFIX)
    if (MSVC AND CMAKE_BUILD_TYPE MATCHES "Debug")
        set(DEBUG_SUFFIX "d")
    endif ()
    set(QT_INSTALL_PATH "${CMAKE_PREFIX_PATH}")
    if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
        set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
            set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        endif ()
    endif ()
    if (EXISTS "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
    endif ()
    foreach (QT_LIB Core Gui Widgets)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/bin/Qt6${QT_LIB}${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
    endforeach (QT_LIB)
endif ()
