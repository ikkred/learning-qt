#ifndef PREVIEWDIALOG_H
#define PREVIEWDIALOG_H

#include <QDialog>
#include <QPixmap>

class QLabel;

// 双击看大图，就这么一个窗口
class PreviewDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PreviewDialog(const QString &path, QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QPixmap m_pix;
    QLabel *m_label = nullptr;
};

#endif // PREVIEWDIALOG_H
