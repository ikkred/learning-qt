cmake_minimum_required(VERSION 3.19)

project(PaintBoard LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(PaintBoard WIN32
    main.cpp
    widget.h
    widget.cpp
    paintarea.h
    paintarea.cpp
)

target_link_libraries(PaintBoard PRIVATE Qt6::Widgets)
