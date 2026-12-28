#include "paintarea.h"

#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>

PaintArea::PaintArea(QWidget *parent)
    : QWidget(parent)
{
    // 尺寸没变时不用整块重绘，只刷脏区域就够
    setAttribute(Qt::WA_StaticContents);
    setCursor(Qt::CrossCursor);
    setMinimumSize(320, 240);
}

void PaintArea::ensureImage()
{
    if (!m_image.isNull() && m_image.size() == size())
        return;

    QImage fresh(size(), QImage::Format_ARGB32);
    fresh.fill(Qt::white);

    // 窗口变大时把原来的画留住，不然一拉窗口全白
    if (!m_image.isNull()) {
        QPainter p(&fresh);
        p.drawImage(0, 0, m_image);
    }
    m_image = fresh;
}

void PaintArea::paintEvent(QPaintEvent *)
{
    ensureImage();
    QPainter p(this);
    p.drawImage(0, 0, m_image);
}

void PaintArea::drawLineTo(const QPoint &end)
{
    QPainter p(&m_image);
    p.setPen(QPen(m_color, m_width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

    if (m_lastPoint == end)
        p.drawPoint(end); // 只点一下也要留下一个点
    else
        p.drawLine(m_lastPoint, end);

    // 只刷新这一小条，别整块重绘
    update(QRect(m_lastPoint, end).normalized().adjusted(-m_width, -m_width,
                                                          m_width, m_width));
    m_lastPoint = end;
}

void PaintArea::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;

    ensureImage();
    m_drawing = true;
    m_lastPoint = event->position().toPoint();
    drawLineTo(m_lastPoint);
}

void PaintArea::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_drawing || !(event->buttons() & Qt::LeftButton))
        return;

    drawLineTo(event->position().toPoint());
}

void PaintArea::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_drawing = false;
}

void PaintArea::resizeEvent(QResizeEvent *event)
{
    ensureImage();
    QWidget::resizeEvent(event);
}

void PaintArea::setPenColor(const QColor &c)
{
    if (c.isValid())
        m_color = c;
}

void PaintArea::setPenWidth(int w)
{
    m_width = qBound(1, w, 30);
}

void PaintArea::clearCanvas()
{
    ensureImage();
    m_image.fill(Qt::white);
    update();
}

bool PaintArea::saveImage(const QString &path) const
{
    if (m_image.isNull())
        return false;
    return m_image.save(path, "PNG");
}
