#ifndef WIDGET_H
#define WIDGET_H

#include <QColor>
#include <QWidget>

class PaintArea;
class QPushButton;
class QSlider;

// 主窗口：左边画布，右边一排工具
class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);

private slots:
    void chooseColor();
    void saveToFile();

private:
    void applyColor(const QColor &c);

    PaintArea *m_area = nullptr;
    QPushButton *m_colorBtn = nullptr;
    QSlider *m_widthSlider = nullptr;
};

#endif // WIDGET_H
