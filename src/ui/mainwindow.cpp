#include "mainwindow.h"

#include <QLabel>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("人脸门禁与访客管理系统"));
    resize(1280, 800);
    setMinimumSize(1024, 680);

    QLabel *placeholder = new QLabel(QStringLiteral("系统初始化中……"), this);
    placeholder->setAlignment(Qt::AlignCenter);
    setCentralWidget(placeholder);

    statusBar()->showMessage(QStringLiteral("就绪"));
}
