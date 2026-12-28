#include "widget.h"
#include "paintarea.h"

#include <QColorDialog>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("涂鸦板 V1"));
    resize(820, 560);

    m_area = new PaintArea(this);

    // 颜色按钮直接把当前颜色当背景色，看一眼就知道选的是啥
    m_colorBtn = new QPushButton(this);
    m_colorBtn->setFixedHeight(34);

    m_widthSlider = new QSlider(Qt::Horizontal, this);
    m_widthSlider->setRange(1, 20);
    m_widthSlider->setValue(3);

    auto *widthLabel = new QLabel(QStringLiteral("粗细"), this);
    auto *clearBtn = new QPushButton(QStringLiteral("清空"), this);
    auto *saveBtn = new QPushButton(QStringLiteral("保存 PNG"), this);

    auto *tools = new QVBoxLayout;
    tools->addWidget(m_colorBtn);
    tools->addSpacing(6);
    tools->addWidget(widthLabel);
    tools->addWidget(m_widthSlider);
    tools->addSpacing(6);
    tools->addWidget(clearBtn);
    tools->addWidget(saveBtn);
    tools->addStretch();
    tools->setContentsMargins(10, 10, 10, 10);

    auto *toolsBox = new QWidget(this);
    toolsBox->setLayout(tools);
    toolsBox->setFixedWidth(150);

    auto *layout = new QHBoxLayout(this);
    layout->addWidget(m_area, 1);
    layout->addWidget(toolsBox);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(8);

    connect(m_colorBtn, &QPushButton::clicked, this, &Widget::chooseColor);
    connect(m_widthSlider, &QSlider::valueChanged, m_area, &PaintArea::setPenWidth);
    connect(clearBtn, &QPushButton::clicked, m_area, &PaintArea::clearCanvas);
    connect(saveBtn, &QPushButton::clicked, this, &Widget::saveToFile);

    // 开局黑笔就行，别一进来就弹个选色框挡着画布
    applyColor(Qt::black);
}

void Widget::applyColor(const QColor &c)
{
    m_area->setPenColor(c);
    m_colorBtn->setText(c.name().toUpper());
    m_colorBtn->setStyleSheet(
        QString("background:%1; color:%2; border:1px solid #888;")
            .arg(c.name(), c.lightness() > 128 ? "#000000" : "#ffffff"));
}

void Widget::chooseColor()
{
    QColor c = QColorDialog::getColor(m_area->penColor(), this,
                                      QStringLiteral("挑个颜色"));
    if (!c.isValid())
        return; // 点了取消，保持原色

    applyColor(c);
}

void Widget::saveToFile()
{
    QString path = QFileDialog::getSaveFileName(this, QStringLiteral("保存成 PNG"),
                                                QStringLiteral("drawing.png"),
                                                QStringLiteral("PNG 图片 (*.png)"));
    if (path.isEmpty())
        return;

    if (m_area->saveImage(path))
        QMessageBox::information(this, QStringLiteral("存好了"),
                                 QStringLiteral("文件在 %1").arg(path));
    else
        QMessageBox::warning(this, QStringLiteral("存不下来"),
                             QStringLiteral("写不进去，换个路径试试"));
}
