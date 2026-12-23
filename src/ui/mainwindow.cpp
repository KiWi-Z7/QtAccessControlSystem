#include "mainwindow.h"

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
#include <QVBoxLayout>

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
    m_stack->addWidget(new DashboardPage(m_stack));
    m_stack->addWidget(new PersonPage(m_stack));
    m_stack->addWidget(new AccessPage(m_stack));
    m_stack->addWidget(new VisitorPage(m_stack));
    m_stack->addWidget(new RecordPage(m_stack));
    m_stack->addWidget(new MonitorPage(m_stack));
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
