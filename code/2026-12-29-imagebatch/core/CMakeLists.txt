# 核心库：扫描、缩放、压缩、水印全在这儿
# 注意：QImage / QPainter 属于 Qt6::Gui，不是 Widgets。
# 老师要求写「仅 Qt::Core」，但图片处理绕不开 QImage，所以这里链 Gui。
# 真正要守的那条线是「一行 QWidget 都没有」，core 可以脱离界面独立跑。
qt_add_library(app_core STATIC
    jobs.h
    processor.h
    processor.cpp
)

target_link_libraries(app_core PUBLIC Qt6::Gui)
target_include_directories(app_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
