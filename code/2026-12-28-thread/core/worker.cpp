#include "worker.h"

#include <QCoreApplication>
#include <QDebug>
#include <QThread>

#include <chrono>
#include <thread>

Worker::Worker(QObject *parent)
    : QObject(parent)
{
}

void Worker::requestCancel()
{
    // 只是把一个原子变量置位，任何线程调都安全
    m_cancel.store(true);
}

void Worker::startWork(int total)
{
    m_cancel.store(false);

    qDebug() << "干活的线程是:" << QThread::currentThread()
             << " 主线程是:" << QCoreApplication::instance()->thread();

    int done = 0;
    for (int i = 1; i <= total; ++i) {
        // 每一步抬头看一眼旗子，举起来了就自己收手
        if (m_cancel.load())
            break;

        std::this_thread::sleep_for(std::chrono::milliseconds(120));

        done = i;
        TaskProgress p;
        p.done = done;
        p.total = total;
        p.note = QStringLiteral("第 %1 步").arg(done);
        emit progress(p); // 跨线程发出去，主线程那边排队接
    }

    const bool canceled = (done < total);
    emit finished(canceled, QStringLiteral("跑了 %1/%2 步").arg(done).arg(total));
}
