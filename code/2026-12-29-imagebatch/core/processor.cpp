#include "processor.h"

#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QThread>

namespace {

// 输出目录里已经有同名文件了，就加个 _1 _2 往后躲，别把上一批覆盖掉
QString uniqueTarget(const QDir &dir, const QString &baseName)
{
    QString name = baseName + QStringLiteral(".jpg");
    int n = 1;
    while (dir.exists(name))
        name = QStringLiteral("%1_%2.jpg").arg(baseName).arg(n++);
    return dir.filePath(name);
}

QString humanSize(qint64 bytes)
{
    if (bytes <= 0)
        return QStringLiteral("0B");
    if (bytes < 1024)
        return QStringLiteral("%1B").arg(bytes);
    if (bytes < 1024 * 1024)
        return QStringLiteral("%1KB").arg(bytes / 1024.0, 0, 'f', 0);
    return QStringLiteral("%1MB").arg(bytes / 1024.0 / 1024.0, 0, 'f', 1);
}

} // namespace

Processor::Processor(QObject *parent)
    : QObject(parent)
{
}

void Processor::requestCancel()
{
    m_cancel.store(true);
}

void Processor::runBatch(const QStringList &files, const BatchSettings &settings)
{
    m_cancel.store(false);

    QDir outDir(settings.outDir);
    if (!outDir.exists() && !QDir().mkpath(settings.outDir)) {
        JobResult bad;
        bad.ok = false;
        bad.message = QStringLiteral("输出目录建不出来：") + settings.outDir;
        emit oneDone(bad);
        emit batchDone(false, 0, files.size(), 0, 0);
        return;
    }

    qDebug() << "批处理线程:" << QThread::currentThread();

    int okCount = 0;
    int failCount = 0;
    qint64 bytesIn = 0;
    qint64 bytesOut = 0;
    bool canceled = false;

    for (const QString &path : files) {
        // 每张之前先抬头看一眼旗子
        if (m_cancel.load()) {
            canceled = true;
            break;
        }

        JobResult r;
        r.inPath = path;
        r.bytesIn = QFileInfo(path).size();

        QImage img(path);
        if (img.isNull()) {
            r.ok = false;
            r.message = QStringLiteral("读不出来，可能是格式不支持");
        } else {
            // 只缩不放：本来就没超的图别给放大糊了
            if (qMax(img.width(), img.height()) > settings.maxEdge) {
                img = img.scaled(settings.maxEdge, settings.maxEdge,
                                 Qt::KeepAspectRatio, Qt::SmoothTransformation);
            }

            if (settings.watermark && !settings.watermarkText.isEmpty()) {
                QPainter p(&img);
                p.setRenderHint(QPainter::Antialiasing);
                QFont f = p.font();
                f.setPixelSize(qMax(16, img.width() / 36));
                f.setBold(true);
                p.setFont(f);
                p.setPen(QColor(255, 255, 255, 205));
                const int margin = qMax(12, img.width() / 40);
                p.drawText(img.rect().adjusted(margin, margin, -margin, -margin),
                           Qt::AlignRight | Qt::AlignBottom, settings.watermarkText);
            }

            const QString outPath = uniqueTarget(outDir,
                                                QFileInfo(path).completeBaseName());
            if (img.save(outPath, "JPG", settings.quality)) {
                r.ok = true;
                r.outPath = outPath;
                r.bytesOut = QFileInfo(outPath).size();
                r.message = QStringLiteral("%1×%2  %3 → %4")
                                .arg(img.width())
                                .arg(img.height())
                                .arg(humanSize(r.bytesIn), humanSize(r.bytesOut));
            } else {
                r.ok = false;
                r.message = QStringLiteral("存不进去，检查输出目录权限");
            }
        }

        if (r.ok) {
            ++okCount;
            bytesIn += r.bytesIn;
            bytesOut += r.bytesOut;
        } else {
            ++failCount;
        }
        emit oneDone(r);
    }

    emit batchDone(canceled, okCount, failCount, bytesIn, bytesOut);
}
