#include "mainwindow.h"

#include "data/dao/alertdao.h"
#include "data/dao/devicedao.h"
#include "net/devicelink.h"
#include "net/doorsimulator.h"
#include "pages/accesspage.h"
#include "pages/dashboardpage.h"
#include "pages/monitorpage.h"
#include "pages/personpage.h"
#include "pages/recordpage.h"
#include "pages/visitorpage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();
    setupComm();
}

MainWindow::~MainWindow()
{
    shutdownComm();
}

DeviceLink *MainWindow::deviceLink() const
{
    return m_deviceLink;
}

DoorSimulator *MainWindow::simulator() const
{
    return m_simulator;
}

void MainWindow::setupUi()
{
    setWindowTitle(QStringLiteral("人脸门禁与访客管理系统"));
    resize(1280, 800);
    setMinimumSize(1024, 680);

    m_pageNames << QStringLiteral("总览看板")
                << QStringLiteral("人员管理")
                << QStringLiteral("门禁通行")
                << QStringLiteral("访客预约")
                << QStringLiteral("通行记录")
                << QStringLiteral("通信监控");

    QWidget *central = new QWidget(this);
    QHBoxLayout *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    rootLayout->addWidget(createSidebar());

    m_stack = new QStackedWidget(central);
    m_stack->setObjectName(QStringLiteral("pageStack"));
    m_dashboardPage = new DashboardPage(m_stack);
    m_stack->addWidget(m_dashboardPage);
    m_stack->addWidget(new PersonPage(m_stack));
    m_accessPage = new AccessPage(m_stack);
    m_stack->addWidget(m_accessPage);
    m_stack->addWidget(new VisitorPage(m_stack));
    RecordPage *recordPage = new RecordPage(m_stack);
    m_stack->addWidget(recordPage);
    // 门禁通行产生新记录后刷新通行记录页（当前筛选条件不变）
    if (m_accessPage) {
        connect(m_accessPage, &AccessPage::passRecorded, recordPage, &RecordPage::refresh);
    }
    m_monitorPage = new MonitorPage(m_stack);
    m_stack->addWidget(m_monitorPage);
    rootLayout->addWidget(m_stack, 1);

    setCentralWidget(central);

    // 默认进入总览看板
    if (!m_navButtons.isEmpty()) {
        m_navButtons.first()->setChecked(true);
        switchPage(0);
    }
}

QWidget *MainWindow::createSidebar()
{
    QFrame *sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(196);

    QVBoxLayout *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 0, 0, 12);
    layout->setSpacing(0);

    // 顶部标题区
    QWidget *header = new QWidget(sidebar);
    header->setObjectName(QStringLiteral("sidebarHeader"));
    QVBoxLayout *headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(18, 22, 18, 18);
    headerLayout->setSpacing(4);

    QLabel *title = new QLabel(QStringLiteral("门禁与访客管理"), header);
    title->setObjectName(QStringLiteral("appTitle"));
    headerLayout->addWidget(title);

    QLabel *subTitle = new QLabel(QStringLiteral("Access Control System"), header);
    subTitle->setObjectName(QStringLiteral("appSubTitle"));
    headerLayout->addWidget(subTitle);

    layout->addWidget(header);

    // 导航按钮
    for (int i = 0; i < m_pageNames.size(); ++i) {
        layout->addWidget(createNavButton(m_pageNames.at(i), i));
    }

    layout->addStretch();

    QLabel *footer = new QLabel(QStringLiteral("Qt 5.12 · SQLite · TCP"), sidebar);
    footer->setObjectName(QStringLiteral("sidebarFooter"));
    footer->setAlignment(Qt::AlignCenter);
    layout->addWidget(footer);

    return sidebar;
}

QPushButton *MainWindow::createNavButton(const QString &text, int pageIndex)
{
    QPushButton *button = new QPushButton(text, this);
    button->setObjectName(QStringLiteral("navButton"));
    button->setCheckable(true);
    button->setAutoExclusive(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setFixedHeight(44);
    connect(button, &QPushButton::clicked, this, [this, pageIndex]() {
        switchPage(pageIndex);
    });
    m_navButtons.append(button);
    return button;
}

void MainWindow::switchPage(int pageIndex)
{
    if (pageIndex < 0 || pageIndex >= m_stack->count()) {
        return;
    }
    m_stack->setCurrentIndex(pageIndex);
    statusBar()->showMessage(QStringLiteral("当前页面：%1").arg(m_pageNames.value(pageIndex)));
}

void MainWindow::setupComm()
{
    // 虚拟门锁：独立线程 + 本机 9100 端口
    m_simThread = new QThread(this);
    m_simulator = new DoorSimulator;
    m_simulator->moveToThread(m_simThread);
    connect(m_simThread, &QThread::finished, m_simulator, &QObject::deleteLater);
    m_simThread->start();
    QMetaObject::invokeMethod(m_simulator, "start", Qt::QueuedConnection, Q_ARG(quint16, 9100));

    // 通信客户端：独立线程，自动连接 127.0.0.1:9100（失败自动重连）
    m_linkThread = new QThread(this);
    m_deviceLink = new DeviceLink;
    m_deviceLink->moveToThread(m_linkThread);
    connect(m_linkThread, &QThread::finished, m_deviceLink, &QObject::deleteLater);
    m_linkThread->start();

    // 稍等虚拟门锁开始监听后再连接，连接失败会自动重连
    QTimer::singleShot(300, m_deviceLink, [this]() {
        m_deviceLink->connectToDevice(QStringLiteral("127.0.0.1"), 9100);
    });

    // 门禁通行页注入通信客户端
    if (m_accessPage) {
        m_accessPage->setDeviceLink(m_deviceLink);
    }
    // 通信监控页注入通信客户端与虚拟门锁
    if (m_monitorPage) {
        m_monitorPage->setCommObjects(m_deviceLink, m_simulator);
    }
    // 总览看板注入通信客户端（设备状态灯）
    if (m_dashboardPage) {
        m_dashboardPage->setDeviceLink(m_deviceLink);
    }
    setupAlerts();

    // 状态栏设备连接状态
    m_connStatusLabel = new QLabel(this);
    m_connStatusLabel->setObjectName(QStringLiteral("connStatus"));
    statusBar()->addPermanentWidget(m_connStatusLabel);

    connect(m_deviceLink, &DeviceLink::connectedChanged, this, [this](bool connected) {
        m_commConnected = connected;
        if (!connected) {
            m_commOnline = false;
        }
        updateCommStatus();
    });
    connect(m_deviceLink, &DeviceLink::deviceOnlineChanged, this, [this](bool online) {
        m_commOnline = online;
        updateCommStatus();
    });

    updateCommStatus();
}

void MainWindow::setupAlerts()
{
    if (!m_deviceLink) {
        return;
    }

    // 连接断开 / 恢复
    connect(m_deviceLink, &DeviceLink::connectedChanged, this, [this](bool connected) {
        if (connected) {
            if (m_hadDisconnect) {
                AlertDao::add(QStringLiteral("info"), QStringLiteral("device_online"),
                              QStringLiteral("门禁设备已重新连接并恢复在线"));
                m_hadDisconnect = false;
            }
            m_commEverConnected = true;
        } else if (m_commEverConnected) {
            AlertDao::add(QStringLiteral("warning"), QStringLiteral("device_offline"),
                          QStringLiteral("门禁设备连接断开，客户端正在自动重连"));
            m_hadDisconnect = true;
        }
    });

    // 设备上/下线时同步更新 device 表在线状态与最近在线时间
    connect(m_deviceLink, &DeviceLink::deviceOnlineChanged, this, [](bool online) {
        DeviceDao::setOnline(1, online);
    });

    // 心跳超时
    connect(m_deviceLink, &DeviceLink::heartbeatTimeout, this, [this]() {
        AlertDao::add(QStringLiteral("error"), QStringLiteral("heartbeat_timeout"),
                      QStringLiteral("超过 5 秒未收到设备心跳，判定门禁设备离线"));
    });

    // 非法报文
    connect(m_deviceLink, &DeviceLink::invalidFrameReceived, this, [this](const QString &, const QString &reason) {
        AlertDao::add(QStringLiteral("warning"), QStringLiteral("invalid_frame"),
                      QStringLiteral("丢弃非法报文：%1").arg(reason));
    });

    // 命令失败（超时重试耗尽 / 设备未连接等）
    connect(m_deviceLink, &DeviceLink::commandFailed, this, [this](quint32 seq, const QString &reason) {
        AlertDao::add(QStringLiteral("warning"), QStringLiteral("command_failed"),
                      QStringLiteral("命令 seq=%1 执行失败：%2").arg(seq).arg(reason));
    });

    // 门锁返回非 0 错误码
    connect(m_deviceLink, &DeviceLink::commandAcked, this, [this](quint32, int code, const QString &msg) {
        if (code != 0) {
            AlertDao::add(QStringLiteral("error"), QStringLiteral("door_error"),
                          QStringLiteral("门锁返回错误码 %1：%2").arg(code).arg(msg));
        }
    });
}

void MainWindow::shutdownComm()
{
    if (m_deviceLink && m_linkThread && m_linkThread->isRunning()) {
        QMetaObject::invokeMethod(m_deviceLink, "disconnectFromDevice", Qt::BlockingQueuedConnection);
    }
    if (m_simulator && m_simThread && m_simThread->isRunning()) {
        QMetaObject::invokeMethod(m_simulator, "stop", Qt::BlockingQueuedConnection);
    }
    if (m_linkThread) {
        m_linkThread->quit();
        m_linkThread->wait(2000);
    }
    if (m_simThread) {
        m_simThread->quit();
        m_simThread->wait(2000);
    }
    m_deviceLink = nullptr;
    m_simulator = nullptr;
    m_linkThread = nullptr;
    m_simThread = nullptr;
}

void MainWindow::updateCommStatus()
{
    if (!m_connStatusLabel) {
        return;
    }
    if (m_commConnected && m_commOnline) {
        m_connStatusLabel->setText(QStringLiteral("● 门禁设备在线  127.0.0.1:9100"));
        m_connStatusLabel->setStyleSheet(QStringLiteral("color: #4caf50; padding: 0 8px;"));
    } else if (m_commConnected) {
        m_connStatusLabel->setText(QStringLiteral("● 门禁设备连接中…"));
        m_connStatusLabel->setStyleSheet(QStringLiteral("color: #e6c15a; padding: 0 8px;"));
    } else {
        m_connStatusLabel->setText(QStringLiteral("● 门禁设备离线，重连中…"));
        m_connStatusLabel->setStyleSheet(QStringLiteral("color: #e06c6c; padding: 0 8px;"));
    }
}
