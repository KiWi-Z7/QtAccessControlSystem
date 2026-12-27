#include "ui/mainwindow.h"
#include "data/database.h"
#include "net/protocol.h"

#include <QApplication>
#include <QFile>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    // 跨线程信号槽传递自定义结构需要先注册元类型
    qRegisterMetaType<ProtocolMessage>("ProtocolMessage");
    a.setApplicationName(QStringLiteral("AccessControl"));
    a.setApplicationDisplayName(QStringLiteral("人脸门禁与访客管理系统"));

    // 加载全局样式表
    QFile styleFile(QStringLiteral(":/style.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        a.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }

    // 初始化数据库（建库、建表、种子数据）
    if (!Database::instance().open()) {
        QMessageBox::critical(nullptr,
                              QStringLiteral("数据库初始化失败"),
                              Database::instance().lastError());
        return 1;
    }

    MainWindow w;
    w.show();

    const int ret = a.exec();
    Database::instance().close();
    return ret;
}
