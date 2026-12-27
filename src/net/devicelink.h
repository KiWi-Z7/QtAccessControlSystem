#ifndef DEVICELINK_H
#define DEVICELINK_H

#include "protocol.h"

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>

class QTcpSocket;
class QTimer;

/**
 * 上位机 -> 虚拟门锁 的通信客户端（QTcpSocket）。
 * 应创建后 moveToThread 到独立线程使用。
 * 内置：JSON 行分帧、心跳看门狗（超时判离线）、命令 ACK 超时重试（默认 2s / 重试 2 次）、
 * 重复 seq 去重、非法字段丢弃、断线自动重连。
 */
class DeviceLink : public QObject
{
    Q_OBJECT

public:
    explicit DeviceLink(QObject *parent = nullptr);
    ~DeviceLink() override;

    bool isConnected() const;
    bool isDeviceOnline() const;
    QString deviceId() const;
    QString host() const;
    quint16 port() const;

public slots:
    void connectToDevice(const QString &host, quint16 port = 9100);
    void disconnectFromDevice();
    // 发送需要 ACK 的命令，返回本次分配的 seq
    quint32 sendCommand(const QString &msgType, const QJsonObject &payload = QJsonObject());
    void setCommandTimeoutMs(int ms);
    void setMaxRetries(int retries);
    void setHeartbeatTimeoutMs(int ms);

signals:
    void connectedChanged(bool connected);
    void deviceOnlineChanged(bool online);
    void frameSent(const QString &jsonLine);
    void frameReceived(const QString &jsonLine);
    void invalidFrameReceived(const QString &jsonLine, const QString &reason);
    void messageReceived(const ProtocolMessage &message);
    void commandDispatched(quint32 seq, const QString &msgType);
    void commandAcked(quint32 seq, int code, const QString &msg);
    void commandFailed(quint32 seq, const QString &reason);
    void duplicateIgnored(quint32 seq, const QString &msgType);
    void heartbeatTimeout();
    void connectionError(const QString &detail);
    void logMessage(const QString &text);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError();
    void onWatchdogTick();
    void onReconnectTimeout();

private:
    struct PendingCommand
    {
        quint32 seq = 0;
        QString msgType;
        QByteArray frame;
        int retries = 0;
        QTimer *timer = nullptr;
    };

    void ensureInitialized();
    void handleLine(const QByteArray &line);
    void processMessage(const ProtocolMessage &message);
    void onCommandTimeout(quint32 seq);
    void failAllPending(const QString &reason);
    void refreshActivity();
    void setDeviceOnline(bool online);
    void sendFrame(const QByteArray &frame);
    void scheduleReconnect();

    QTcpSocket *m_socket = nullptr;
    QTimer *m_watchdog = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    QByteArray m_buffer;
    QHash<quint32, PendingCommand *> m_pending;
    QSet<quint32> m_seenDeviceSeqs;

    QString m_host;
    quint16 m_port = 9100;
    QString m_deviceId = QStringLiteral("door-01");
    quint32 m_nextSeq = 1;
    int m_commandTimeoutMs = 2000;
    int m_maxRetries = 2;
    int m_heartbeatTimeoutMs = 5000;
    qint64 m_lastActivityMs = 0;
    bool m_deviceOnline = false;
    bool m_autoReconnect = false;
};

#endif // DEVICELINK_H
