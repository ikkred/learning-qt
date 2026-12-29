# 界面层：窗口、缩略图墙、进度条，只链 core 和 Widgets
qt_add_executable(app_ui WIN32
    main.cpp
)

target_link_libraries(app_ui PRIVATE app_core Qt6::Widgets)
