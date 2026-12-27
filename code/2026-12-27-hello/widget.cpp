#include "widget.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("ikkred 的 Qt 学习窗口"));
    resize(360, 200);

    // 子控件都挂在 this 下，由对象树负责释放，不需要手动 delete
    m_label = new QLabel(QStringLiteral("点击按钮试试"), this);
    m_label->setAlignment(Qt::AlignCenter);

    auto *button = new QPushButton(QStringLiteral("记一次点击"), this);

    // 用布局管理器排布，避免手写 setGeometry 的绝对坐标
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_label);
    layout->addWidget(button);

    connect(button, &QPushButton::clicked, this, &Widget::onButtonClicked);
}

void Widget::onButtonClicked()
{
    ++m_count;
    m_label->setText(QStringLiteral("已点击 %1 次").arg(m_count));
}
