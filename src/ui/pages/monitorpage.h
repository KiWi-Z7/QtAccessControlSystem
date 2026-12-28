#ifndef MONITORPAGE_H
#define MONITORPAGE_H

#include "net/protocol.h"

#include <QHash>
#include <QWidget>

class DeviceLink;
class DoorSimulator;
class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QSpinBox;
class QTableWidget;

/**
 * 通信监控页：实时展示收发报文（方向 / 类型 / seq / 耗时 / 原始 JSON）、
 * 设备连接与心跳状态、通信日志，并提供虚拟门锁故障注入面板。
 */
class MonitorPage : public QWidget
{
    Q_OBJECT

public:
    explicit MonitorPage(QWidget *parent = nullptr);

    // 注入通信层对象（对象位于各自工作线程，信号自动排队到界面线程）
    void setCommObjects(DeviceLink *link, DoorSimulator *sim);

private slots:
    void onFrameSent(const QString &json);
    void onFrameReceived(const QString &json);
    void onDeviceMessage(const ProtocolMessage &message);
    void onLogFromLink(const QString &text);
    void onLogFromSim(const QString &text);
    void onClearFrames();
    void onOfflineToggled(bool checked);
    void onDelayChanged(int ms);
    void onDropRateChanged(int percent);
    void onDropNextClicked();
    void onErrorCodeChanged(int code);
    void onResetFaults();

private:
    void setupUi();
    QWidget *createStatusCard();
    QWidget *createFrameCard();
    QWidget *createFaultCard();
    QWidget *createLogCard();
    void appendFrameRow(const QString &direction, const QString &json, bool received);
    void appendLog(const QString &source, const QString &text);
    void updateLinkState();
    void updateCounters();

    DeviceLink *m_link = nullptr;
    DoorSimulator *m_sim = nullptr;

    QLabel *m_stateLabel = nullptr;
    QLabel *m_heartbeatLabel = nullptr;
    QLabel *m_counterLabel = nullptr;
    QLabel *m_frameCountLabel = nullptr;
    QTableWidget *m_frameTable = nullptr;
    QPlainTextEdit *m_logEdit = nullptr;

    // 故障注入面板
    QCheckBox *m_offlineCheck = nullptr;
    QSpinBox *m_delaySpin = nullptr;
    QSpinBox *m_dropRateSpin = nullptr;
    QSpinBox *m_errorCodeSpin = nullptr;

    int m_sentFrames = 0;
    int m_recvFrames = 0;
    int m_invalidFrames = 0;
    int m_duplicateCount = 0;
    bool m_connected = false;
    bool m_online = false;

    // 记录上位机命令首次发送时刻，用于计算 ACK 耗时
    QHash<quint32, qint64> m_sentMs;
};

#endif // MONITORPAGE_H
