cmake_minimum_required(VERSION 3.19)

project(ThreadLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
qt_standard_project_setup()

# 先核心库，再界面；界面单向依赖核心
add_subdirectory(core)
add_subdirectory(ui)
