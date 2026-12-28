# 界面层：只有 main.cpp，链接核心库和 Widgets
qt_add_executable(app_ui WIN32
    main.cpp
)

target_link_libraries(app_ui PRIVATE app_core Qt6::Widgets)
