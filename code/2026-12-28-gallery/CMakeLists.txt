cmake_minimum_required(VERSION 3.19)

project(PicGallery LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
qt_standard_project_setup()

qt_add_executable(PicGallery WIN32
    main.cpp
    collectionmodel.h
    collectionmodel.cpp
    filterproxy.h
    filterproxy.cpp
    itemdelegate.h
    itemdelegate.cpp
    previewdialog.h
    previewdialog.cpp
    mainwindow.h
    mainwindow.cpp
)

target_link_libraries(PicGallery PRIVATE Qt6::Widgets)
