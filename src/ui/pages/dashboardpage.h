#ifndef DASHBOARDPAGE_H
#define DASHBOARDPAGE_H

#include <QWidget>

class DeviceLink;
class QLabel;
class QPushButton;
class QTableWidget;
class QTimer;

/**
 * 总览看板：门禁设备状态、今日通行 / 拒绝数、访客在有效期数、最近告警列表。
 */
class DashboardPage : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardPage(QWidget *parent = nullptr);

    void setDeviceLink(DeviceLink *link);

public slots:
    void refresh();

private slots:
    void onAckSelected();
    void onAckAll();

private:
    void setupUi();
    QWidget *createDeviceCard();
    QWidget *createStatCard(const QString &title, const QString &subText, QLabel **valueOut);
    QWidget *createAlertCard();
    void updateDeviceCard();
    void updateStats();
    void updateAlerts();

    DeviceLink *m_link = nullptr;
    bool m_connected = false;
    bool m_online = false;

    QTimer *m_timer = nullptr;
    QLabel *m_deviceStateLabel = nullptr;
    QLabel *m_allowValue = nullptr;
    QLabel *m_denyValue = nullptr;
    QLabel *m_visitorValue = nullptr;
    QLabel *m_alertCountLabel = nullptr;
    QTableWidget *m_alertTable = nullptr;
    QPushButton *m_ackBtn = nullptr;
    QPushButton *m_ackAllBtn = nullptr;
};

#endif // DASHBOARDPAGE_H
