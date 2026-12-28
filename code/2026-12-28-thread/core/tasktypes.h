// 跨线程传的自定义结构体，先声明成元类型，不然队列连接传不过去
#pragma once

#include <QMetaType>
#include <QString>

struct TaskProgress
{
    int done = 0;
    int total = 0;
    QString note;
};

Q_DECLARE_METATYPE(TaskProgress)
