#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // 这两个名字要在建 QSettings / 用 QStandardPaths 之前设好，
    // 不然配置文件和数据目录会跑到别的名字下面去
    QCoreApplication::setOrganizationName(QStringLiteral("ikkred"));
    QCoreApplication::setApplicationName(QStringLiteral("PicGallery"));

    MainWindow w;
    w.show();

    return app.exec();
}
