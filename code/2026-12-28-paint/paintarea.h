#ifndef PAINTAREA_H
#define PAINTAREA_H

#include <QColor>
#include <QImage>
#include <QPoint>
#include <QWidget>

// 画布：鼠标拖就出线，笔迹直接画在一张 QImage 上
class PaintArea : public QWidget
{
    Q_OBJECT

public:
    explicit PaintArea(QWidget *parent = nullptr);

    QColor penColor() const { return m_color; }

public slots:
    void setPenColor(const QColor &c);
    void setPenWidth(int w);
    void clearCanvas();

public:
    bool saveImage(const QString &path) const;

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void ensureImage();
    void drawLineTo(const QPoint &end);

    QImage m_image;
    QColor m_color = Qt::black;
    int m_width = 3;
    QPoint m_lastPoint;
    bool m_drawing = false;
};

#endif // PAINTAREA_H
