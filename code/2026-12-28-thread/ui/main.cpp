#include "worker.h"
#include "tasktypes.h"

#include <QApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaObject>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ikkred"));
    QCoreApplication::setApplicationName(QStringLiteral("ThreadLab"));

    // 自定义结构体要过队列连接，先登记名字
    qRegisterMetaType<TaskProgress>("TaskProgress");

    QWidget win;
    win.setWindowTitle(QStringLiteral("前台和后厨（自己写的版本）"));
    win.resize(560, 460);

    auto *status = new QLabel(QStringLiteral("还没开工"), &win);
    auto *bar = new QProgressBar(&win);
    bar->setRange(0, 100);
    auto *startBtn = new QPushButton(QStringLiteral("开始 20 步"), &win);
    auto *cancelBtn = new QPushButton(QStringLiteral("叫停"), &win);
    cancelBtn->setEnabled(false);
    auto *log = new QPlainTextEdit(&win);
    log->setReadOnly(true);

    QThread thread;
    QPointer<Worker> worker = new Worker; // 故意不给它 GUI 父对象，好整体搬进后厨
    worker->moveToThread(&thread);
    QObject::connect(&thread, &QThread::finished, worker, &QObject::deleteLater);

    QObject::connect(startBtn, &QPushButton::clicked, [&] {
        startBtn->setEnabled(false);
        cancelBtn->setEnabled(true);
        status->setText(QStringLiteral("后厨干活中，界面还能动"));
        if (!thread.isRunning())
            thread.start();
        // 按传菜铃：让后台线程去调 startWork
        QMetaObject::invokeMethod(worker, "startWork", Qt::QueuedConnection,
                                  Q_ARG(int, 20));
    });

    QObject::connect(cancelBtn, &QPushButton::clicked, [&] {
        if (worker)
            worker->requestCancel(); // 直接置标志，不走信号槽
        status->setText(QStringLiteral("旗子举起来了，下一步就停"));
    });

    // 注意第三个参数：必须有接收方上下文（这里用 &win）
    // 不写上下文的话 lambda 会在发信号的线程（后厨）里直接跑，一碰界面就崩
    QObject::connect(worker, &Worker::progress, &win, [&](const TaskProgress &p) {
        bar->setValue(p.done * 100 / p.total);
        log->appendPlainText(QStringLiteral("[进度] %1/%2 %3")
                                 .arg(p.done).arg(p.total).arg(p.note));
    });

    QObject::connect(worker, &Worker::finished, &win, [&](bool canceled, const QString &summary) {
        startBtn->setEnabled(true);
        cancelBtn->setEnabled(false);
        status->setText(canceled ? QStringLiteral("停了") : QStringLiteral("全干完了"));
        log->appendPlainText(QStringLiteral("[收工] %1，%2")
                                 .arg(canceled ? QStringLiteral("取消")
                                               : QStringLiteral("正常结束"))
                                 .arg(summary));
    });

    // 关窗前有话要说：先举旗，再 quit，最后等它真走
    QObject::connect(&app, &QApplication::aboutToQuit, [&] {
        if (worker)
            worker->requestCancel();
        thread.quit();
        if (!thread.wait(2000))
            log->appendPlainText(QStringLiteral("[警告] 线程没在两秒内退出"));
    });

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(startBtn);
    buttons->addWidget(cancelBtn);

    auto *layout = new QVBoxLayout(&win);
    layout->addWidget(status);
    layout->addWidget(bar);
    layout->addLayout(buttons);
    layout->addWidget(log, 1);

    win.show();
    return app.exec();
}
