#ifndef DOORSIMULATOR_H
#define DOORSIMULATOR_H

#include "protocol.h"

#include <QHash>
#include <QObject>
#include <QString>

class QTcpServer;
class QTcpSocket;
class QTimer;

/**
 * 内置虚拟门锁模拟器（QTcpServer）。
 * 应创建后 moveToThread 到独立线程使用，所有 socket / 定时器在 start() 时于该线程创建。
 * 支持故障注入：离线、响应延迟、随机丢包、确定性丢包、强制错误码。
 */
class DoorSimulator : public QObject
{
    Q_OBJECT

public:
    explicit DoorSimulator(QObject *parent = nullptr);
    ~DoorSimulator() override;

    bool isListening() const;
    bool hasClient() const;
    quint16 port() const;

public slots:
    void start(quint16 port = 9100);
    void stop();

    // 故障注入
    void setOffline(bool offline);
    void setResponseDelayMs(int ms);
    void setDropRatePercent(int percent);
    void setDropNextCommands(int count);
    void setForceErrorCode(int code);
    void setHeartbeatIntervalMs(int ms);

signals:
    void frameReceived(const QString &jsonLine);
    void frameSent(const QString &jsonLine);
    void clientConnected();
    void clientDisconnected();
    void listeningChanged(bool listening);
    void logMessage(const QString &text);

private slots:
    void onNewConnection();
    void onClientDisconnected();
    void onClientReadyRead();
    void onHeartbeatTick();

private:
    void ensureServer();
    void handleCommand(const ProtocolMessage &message);
    void respondAck(const ProtocolMessage &command, int code, const QString &text);
    void sendMessage(const QString &type, quint32 seq, const QJsonObject &payload);
    void sendFrame(const QByteArray &frame);
    quint32 nextSeq();

    QTcpServer *m_server = nullptr;
    QTcpSocket *m_client = nullptr;
    QTimer *m_heartbeatTimer = nullptr;
    QByteArray m_buffer;

    quint16 m_port = 9100;
    quint32 m_nextSeq = 1;
    bool m_offline = false;
    bool m_doorOpen = false;

    int m_responseDelayMs = 0;
    int m_dropRatePercent = 0;
    int m_dropNextCommands = 0;
    int m_forceErrorCode = 0;
    int m_heartbeatIntervalMs = 2000;

    QHash<quint32, QByteArray> m_ackCache; // 重复 seq 时直接重发上次 ACK
};

#endif // DOORSIMULATOR_H
