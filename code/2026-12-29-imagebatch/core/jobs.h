// 批处理的参数和每张图的结果，都要跨线程走信号，所以都登记成元类型
#pragma once

#include <QMetaType>
#include <QString>

struct BatchSettings
{
    int maxEdge = 1600;   // 最长边缩到多少像素，本来小的就不放大
    int quality = 85;     // jpg 质量 1~100
    bool watermark = false;
    QString watermarkText;
    QString outDir;
};

Q_DECLARE_METATYPE(BatchSettings)

struct JobResult
{
    QString inPath;
    QString outPath;
    bool ok = false;
    QString message;      // 失败原因，或者一句说明
    qint64 bytesIn = 0;
    qint64 bytesOut = 0;
};

Q_DECLARE_METATYPE(JobResult)
