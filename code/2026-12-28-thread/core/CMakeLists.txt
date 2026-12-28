# 核心库：只放干活的东西，只链 Qt::Core
# 第一版忘了列 worker.h，结果 AUTOMOC 顺着 cpp 的 include 自己找了个，居然也编过了
# 但文档说要列，还是老实列上，免得以后头文件一挪就找不到
qt_add_library(app_core STATIC
    tasktypes.h
    worker.h
    worker.cpp
)

# PUBLIC：核心的公开头文件用了 Qt 的 QObject/QString，下游也得有
target_link_libraries(app_core PUBLIC Qt6::Core)

# 把 core 目录暴露出去，ui 才能 #include "worker.h"
target_include_directories(app_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
