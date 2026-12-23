#include "ui/mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName(QStringLiteral("AccessControl"));
    a.setApplicationDisplayName(QStringLiteral("人脸门禁与访客管理系统"));

    MainWindow w;
    w.show();

    return a.exec();
}
