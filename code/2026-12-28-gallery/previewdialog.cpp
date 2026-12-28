#include "previewdialog.h"

#include <QFileInfo>
#include <QLabel>
#include <QResizeEvent>
#include <QVBoxLayout>

PreviewDialog::PreviewDialog(const QString &path, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QFileInfo(path).fileName());
    m_pix = QPixmap(path);

    m_label = new QLabel(this);
    m_label->setAlignment(Qt::AlignCenter);
    m_label->setText(m_pix.isNull() ? QStringLiteral("这张图打不开") : QString());

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->addWidget(m_label);

    if (!m_pix.isNull()) {
        // 图比屏幕还大的话就按屏幕的七成开窗
        const QSize fit = m_pix.size().scaled(1200, 800, Qt::KeepAspectRatio);
        resize(fit.width() + 12, fit.height() + 12);
    } else {
        resize(320, 160);
    }
}

void PreviewDialog::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    if (!m_pix.isNull())
        m_label->setPixmap(m_pix.scaled(m_label->size(), Qt::KeepAspectRatio,
                                       Qt::SmoothTransformation));
}
