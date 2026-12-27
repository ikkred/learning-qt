#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>

class QLabel;

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);

private slots:
    void onButtonClicked();

private:
    QLabel *m_label = nullptr;
    int m_count = 0;
};

#endif // WIDGET_H
