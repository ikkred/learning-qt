#include "jobs.h"
#include "processor.h"

#include <QApplication>
#include <QCheckBox>
#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QListView>
#include <QMetaObject>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStringList>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ikkred"));
    QCoreApplication::setApplicationName(QStringLiteral("ImageBatch"));

    // 两个自定义结构体都要过队列连接，先登记
    qRegisterMetaType<BatchSettings>("BatchSettings");
    qRegisterMetaType<JobResult>("JobResult");

    QWidget win;
    win.setWindowTitle(QStringLiteral("批量压缩 + 水印（V1）"));
    win.resize(1000, 760);

    // ---- 第一行：选图 ----
    auto *addFilesBtn = new QPushButton(QStringLiteral("添加图片"), &win);
    auto *addDirBtn = new QPushButton(QStringLiteral("添加文件夹"), &win);
    auto *clearBtn = new QPushButton(QStringLiteral("清空"), &win);
    auto *outLabel = new QLabel(QStringLiteral("输出目录：（还没定）"), &win);
    auto *outBtn = new QPushButton(QStringLiteral("改输出目录"), &win);

    // ---- 第二行：参数 ----
    auto *edgeSpin = new QSpinBox(&win);
    edgeSpin->setRange(200, 6000);
    edgeSpin->setValue(1600);
    edgeSpin->setSuffix(QStringLiteral(" px"));
    auto *qualitySpin = new QSpinBox(&win);
    qualitySpin->setRange(10, 100);
    qualitySpin->setValue(85);
    auto *wmCheck = new QCheckBox(QStringLiteral("加水印"), &win);
    auto *wmEdit = new QLineEdit(QStringLiteral("@ikkred"), &win);
    wmEdit->setMaximumWidth(200);

    // ---- 第三行：开跑 ----
    auto *startBtn = new QPushButton(QStringLiteral("开始处理"), &win);
    auto *cancelBtn = new QPushButton(QStringLiteral("取消"), &win);
    cancelBtn->setEnabled(false);
    auto *status = new QLabel(QStringLiteral("还没选图"), &win);

    auto *bar = new QProgressBar(&win);
    bar->setRange(0, 100);
    bar->setValue(0);

    // ---- 缩略图墙 ----
    auto *grid = new QListWidget(&win);
    grid->setViewMode(QListView::IconMode);
    grid->setIconSize(QSize(150, 105));
    grid->setGridSize(QSize(170, 142));
    grid->setResizeMode(QListView::Adjust);
    grid->setMovement(QListView::Static);
    grid->setUniformItemSizes(true);
    grid->setSpacing(4);

    auto *log = new QPlainTextEdit(&win);
    log->setReadOnly(true);
    log->setMaximumBlockCount(500);

    QStringList files;
    QString outDir;
    bool processing = false;  // 后厨线程是常驻的，isRunning() 一直为真，得自己另记一个状态

    auto refreshStatus = [&] {
        if (files.isEmpty())
            status->setText(QStringLiteral("还没选图"));
        else
            status->setText(QStringLiteral("待处理 %1 张").arg(files.size()));
    };

    auto addPaths = [&](const QStringList &paths) {
        int added = 0;
        for (const QString &p : paths) {
            if (!files.contains(p)) {
                files << p;
                ++added;
            }
        }
        if (added > 0 && outDir.isEmpty() && !files.isEmpty()) {
            outDir = QFileInfo(files.first()).absolutePath() + QStringLiteral("/out");
            outLabel->setText(QStringLiteral("输出目录：") + outDir);
        }
        refreshStatus();
    };

    QThread thread;
    QPointer<Processor> proc = new Processor; // 不给 GUI 父对象，整个搬进后厨
    proc->moveToThread(&thread);
    QObject::connect(&thread, &QThread::finished, proc, &QObject::deleteLater);

    // ---- 选图按钮 ----
    QObject::connect(addFilesBtn, &QPushButton::clicked, &win, [&] {
        const QStringList picked = QFileDialog::getOpenFileNames(
            &win, QStringLiteral("挑几张图"),
            files.isEmpty() ? QString() : QFileInfo(files.first()).absolutePath(),
            QStringLiteral("图片 (*.jpg *.jpeg *.png *.bmp *.webp)"));
        if (!picked.isEmpty()) {
            addPaths(picked);
            log->appendPlainText(QStringLiteral("[加入] %1 张").arg(picked.size()));
        }
    });

    QObject::connect(addDirBtn, &QPushButton::clicked, &win, [&] {
        const QString dirPath = QFileDialog::getExistingDirectory(&win, QStringLiteral("选一个放图的文件夹"));
        if (dirPath.isEmpty())
            return;
        QDir dir(dirPath);
        const QStringList names = dir.entryList(
            QStringList{QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"),
                        QStringLiteral("*.png"), QStringLiteral("*.bmp"),
                        QStringLiteral("*.webp")},
            QDir::Files, QDir::Name);
        QStringList paths;
        for (const QString &n : names)
            paths << dir.filePath(n);
        addPaths(paths);
        log->appendPlainText(QStringLiteral("[扫描] %1 → %2 张图").arg(dirPath).arg(paths.size()));
    });

    QObject::connect(clearBtn, &QPushButton::clicked, &win, [&] {
        if (processing)
            return;
        files.clear();
        grid->clear();
        log->clear();
        bar->setValue(0);
        refreshStatus();
    });

    QObject::connect(outBtn, &QPushButton::clicked, &win, [&] {
        const QString picked = QFileDialog::getExistingDirectory(&win, QStringLiteral("输出到哪个文件夹"));
        if (!picked.isEmpty()) {
            outDir = picked;
            outLabel->setText(QStringLiteral("输出目录：") + outDir);
        }
    });

    QObject::connect(wmCheck, &QCheckBox::toggled, &win, [&](bool on) {
        wmEdit->setEnabled(on);
    });
    wmEdit->setEnabled(false);

    // ---- 开跑 / 取消 ----
    QObject::connect(startBtn, &QPushButton::clicked, &win, [&] {
        if (files.isEmpty() || processing)
            return;
        if (outDir.isEmpty()) {
            outDir = QFileInfo(files.first()).absolutePath() + QStringLiteral("/out");
            outLabel->setText(QStringLiteral("输出目录：") + outDir);
        }

        BatchSettings s;
        s.maxEdge = edgeSpin->value();
        s.quality = qualitySpin->value();
        s.watermark = wmCheck->isChecked();
        s.watermarkText = wmEdit->text();
        s.outDir = outDir;

        grid->clear();
        bar->setRange(0, files.size());
        bar->setValue(0);
        processing = true;
        startBtn->setEnabled(false);
        cancelBtn->setEnabled(true);
        status->setText(QStringLiteral("后厨开工，一张一张来"));
        log->appendPlainText(QStringLiteral("[开始] %1 张，最长边 %2px，质量 %3，水印 %4")
                                 .arg(files.size())
                                 .arg(s.maxEdge)
                                 .arg(s.quality)
                                 .arg(s.watermark ? s.watermarkText : QStringLiteral("关")));

        thread.start();
        QMetaObject::invokeMethod(proc, "runBatch", Qt::QueuedConnection,
                                  Q_ARG(QStringList, files), Q_ARG(BatchSettings, s));
    });

    QObject::connect(cancelBtn, &QPushButton::clicked, &win, [&] {
        if (proc)
            proc->requestCancel();
        status->setText(QStringLiteral("旗子举起来了，这张做完就停"));
    });

    // ---- 后厨的回话：注意每个 connect 都带 &win 当上下文 ----
    QObject::connect(proc, &Processor::oneDone, &win, [&](const JobResult &r) {
        bar->setValue(bar->value() + 1);
        if (r.ok) {
            QPixmap thumb(r.outPath);
            if (!thumb.isNull()) {
                QListWidgetItem *item = new QListWidgetItem(
                    QIcon(thumb.scaled(150, 105, Qt::KeepAspectRatio, Qt::SmoothTransformation)),
                    QFileInfo(r.outPath).fileName());
                grid->addItem(item);
                grid->scrollToItem(item);
            }
            log->appendPlainText(QStringLiteral("[好] %1  %2")
                                     .arg(QFileInfo(r.inPath).fileName(), r.message));
        } else {
            log->appendPlainText(QStringLiteral("[失败] %1  %2")
                                     .arg(QFileInfo(r.inPath).fileName(), r.message));
        }
    });

    QObject::connect(proc, &Processor::batchDone, &win,
                     [&](bool canceled, int okCount, int failCount, qint64 bytesIn, qint64 bytesOut) {
        processing = false;
        startBtn->setEnabled(true);
        cancelBtn->setEnabled(false);
        const qint64 saved = bytesIn - bytesOut;
        QString head = canceled ? QStringLiteral("停了") : QStringLiteral("全干完了");
        status->setText(QStringLiteral("%1：成功 %2 张，失败 %3 张").arg(head).arg(okCount).arg(failCount));
        log->appendPlainText(QStringLiteral("[收工] %1  成功 %2  失败 %3  体积 %4MB → %5MB（省了 %6MB）")
                                 .arg(head).arg(okCount).arg(failCount)
                                 .arg(bytesIn / 1024.0 / 1024.0, 0, 'f', 1)
                                 .arg(bytesOut / 1024.0 / 1024.0, 0, 'f', 1)
                                 .arg(saved / 1024.0 / 1024.0, 0, 'f', 1));
    });

    // ---- 关窗前：举旗、下班、等人真走 ----
    QObject::connect(&app, &QApplication::aboutToQuit, &win, [&] {
        if (proc)
            proc->requestCancel();
        thread.quit();
        if (!thread.wait(3000))
            qWarning("线程三秒还没退");
    });

    // ---- 布局 ----
    auto *row1 = new QHBoxLayout;
    row1->addWidget(addFilesBtn);
    row1->addWidget(addDirBtn);
    row1->addWidget(clearBtn);
    row1->addSpacing(12);
    row1->addWidget(outLabel, 1);
    row1->addWidget(outBtn);

    auto *row2 = new QHBoxLayout;
    row2->addWidget(new QLabel(QStringLiteral("最长边"), &win));
    row2->addWidget(edgeSpin);
    row2->addSpacing(8);
    row2->addWidget(new QLabel(QStringLiteral("质量"), &win));
    row2->addWidget(qualitySpin);
    row2->addSpacing(8);
    row2->addWidget(wmCheck);
    row2->addWidget(wmEdit);
    row2->addStretch(1);

    auto *row3 = new QHBoxLayout;
    row3->addWidget(startBtn);
    row3->addWidget(cancelBtn);
    row3->addSpacing(12);
    row3->addWidget(status, 1);

    auto *splitter = new QSplitter(Qt::Vertical, &win);
    splitter->addWidget(grid);
    splitter->addWidget(log);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    auto *layout = new QVBoxLayout(&win);
    layout->addLayout(row1);
    layout->addLayout(row2);
    layout->addLayout(row3);
    layout->addWidget(bar);
    layout->addWidget(splitter, 1);

    win.show();
    return app.exec();
}
