#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QList>
#include <QMainWindow>
#include <QStringList>

class QStackedWidget;
class QPushButton;
class AccessPage;
class DashboardPage;
class MonitorPage;
class QLabel;
class QThread;
class DeviceLink;
class DoorSimulator;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // 供各业务页面访问通信层（对象位于各自工作线程，调用其槽函数会自动排队）
    DeviceLink *deviceLink() const;
    DoorSimulator *simulator() const;

private:
    void setupUi();
    QWidget *createSidebar();
    QPushButton *createNavButton(const QString &text, int pageIndex);
    void switchPage(int pageIndex);

    // 通信层：虚拟门锁与通信客户端各占一个工作线程
    void setupComm();
    void shutdownComm();
    void setupAlerts();
    void updateCommStatus();

    QStackedWidget *m_stack = nullptr;
    AccessPage *m_accessPage = nullptr;
    DashboardPage *m_dashboardPage = nullptr;
    MonitorPage *m_monitorPage = nullptr;
    bool m_commEverConnected = false;
    bool m_hadDisconnect = false;
    QList<QPushButton *> m_navButtons;
    QStringList m_pageNames;

    QThread *m_simThread = nullptr;
    DoorSimulator *m_simulator = nullptr;
    QThread *m_linkThread = nullptr;
    DeviceLink *m_deviceLink = nullptr;
    QLabel *m_connStatusLabel = nullptr;
    bool m_commConnected = false;
    bool m_commOnline = false;
};

#endif // MAINWINDOW_H
