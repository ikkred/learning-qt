#pragma once

#include <QObject>
#include <QString>

#include <atomic>

#include "tasktypes.h"

// 后厨这位：只干活、只报进度，绝不碰界面
class Worker : public QObject
{
    Q_OBJECT

public:
    explicit Worker(QObject *parent = nullptr);

    // 取消：不走信号槽，主线程直接调这个把旗子举起来
    void requestCancel();

public slots:
    // 这个槽会被调进后台线程执行
    void startWork(int total);

signals:
    void progress(const TaskProgress &p);
    void finished(bool canceled, const QString &summary);

private:
    std::atomic<bool> m_cancel{false};
};
