#pragma once

#include <QObject>
#include <QStringList>

#include <atomic>

#include "jobs.h"

// 后厨：一张一张把图缩了、压了、打上水印，然后报告一声
class Processor : public QObject
{
    Q_OBJECT

public:
    explicit Processor(QObject *parent = nullptr);

    // 取消不走信号槽，主线程直接调这个把旗子举起来
    void requestCancel();

public slots:
    void runBatch(const QStringList &files, const BatchSettings &settings);

signals:
    void oneDone(const JobResult &r);
    void batchDone(bool canceled, int okCount, int failCount, qint64 bytesIn, qint64 bytesOut);

private:
    std::atomic<bool> m_cancel{false};
};
