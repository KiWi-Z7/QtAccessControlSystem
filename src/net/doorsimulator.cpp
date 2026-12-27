#include "doorsimulator.h"

#include <QJsonObject>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

namespace {
const char *kDeviceId = "door-01";
const int kAckCacheLimit = 200;
}

DoorSimulator::DoorSimulator(QObject *parent)
    : QObject(parent)
{
}

DoorSimulator::~DoorSimulator()
{
    stop();
}

bool DoorSimulator::isListening() const
{
    return m_server && m_server->isListening();
}

bool DoorSimulator::hasClient() const
{
    return m_client && m_client->state() == QAbstractSocket::ConnectedState;
}

quint16 DoorSimulator::port() const
{
    return m_port;
}

void DoorSimulator::ensureServer()
{
    if (m_server) {
        return;
    }
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &DoorSimulator::onNewConnection);

    m_heartbeatTimer = new QTimer(this);
    m_heartbeatTimer->setInterval(m_heartbeatIntervalMs);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &DoorSimulator::onHeartbeatTick);
}

void DoorSimulator::start(quint16 port)
{
    ensureServer();
    m_port = port;
    m_offline = false;

    if (m_server->isListening()) {
        return;
    }
    if (!m_server->listen(QHostAddress::LocalHost, port)) {
        emit logMessage(QStringLiteral("虚拟门锁监听 127.0.0.1:%1 失败：%2")
                            .arg(port)
                            .arg(m_server->errorString()));
        emit listeningChanged(false);
        return;
    }
    emit logMessage(QStringLiteral("虚拟门锁已启动，监听 %1:%2")
                        .arg(m_server->serverAddress().toString())
                        .arg(m_server->serverPort()));
    emit listeningChanged(true);
}

void DoorSimulator::stop()
{
    m_offline = true;
    if (m_heartbeatTimer) {
        m_heartbeatTimer->stop();
    }
    if (m_server && m_server->isListening()) {
        m_server->close();
        emit listeningChanged(false);
    }
    if (m_client) {
        m_client->disconnectFromHost();
    }
}

void DoorSimulator::setOffline(bool offline)
{
    if (offline == m_offline) {
        return;
    }
    m_offline = offline;

    if (offline) {
        if (m_heartbeatTimer) {
            m_heartbeatTimer->stop();
        }
        if (m_server && m_server->isListening()) {
            m_server->close();
            emit listeningChanged(false);
        }
        if (m_client) {
            emit logMessage(QStringLiteral("故障注入：设备离线，主动断开上位机连接"));
            m_client->disconnectFromHost();
        } else {
            emit logMessage(QStringLiteral("故障注入：设备离线，停止监听"));
        }
    } else {
        ensureServer();
        if (!m_server->isListening()) {
            if (m_server->listen(QHostAddress::LocalHost, m_port)) {
                emit logMessage(QStringLiteral("故障注入解除：设备恢复在线，重新监听 %1").arg(m_port));
                emit listeningChanged(true);
            } else {
                emit logMessage(QStringLiteral("恢复监听失败：%1").arg(m_server->errorString()));
            }
        }
    }
}

void DoorSimulator::setResponseDelayMs(int ms)
{
    m_responseDelayMs = qMax(0, ms);
    emit logMessage(QStringLiteral("故障注入：命令响应延迟 %1 ms").arg(m_responseDelayMs));
}

void DoorSimulator::setDropRatePercent(int percent)
{
    m_dropRatePercent = qBound(0, percent, 100);
    emit logMessage(QStringLiteral("故障注入：随机丢包率 %1%").arg(m_dropRatePercent));
}

void DoorSimulator::setDropNextCommands(int count)
{
    m_dropNextCommands = qMax(0, count);
    emit logMessage(QStringLiteral("故障注入：接下来丢弃 %1 条命令").arg(m_dropNextCommands));
}

void DoorSimulator::setForceErrorCode(int code)
{
    m_forceErrorCode = code;
    if (code == 0) {
        emit logMessage(QStringLiteral("故障注入解除：错误码恢复正常"));
    } else {
        emit logMessage(QStringLiteral("故障注入：命令强制返回错误码 %1").arg(code));
    }
}

void DoorSimulator::setHeartbeatIntervalMs(int ms)
{
    m_heartbeatIntervalMs = qMax(200, ms);
    if (m_heartbeatTimer) {
        m_heartbeatTimer->setInterval(m_heartbeatIntervalMs);
    }
}

void DoorSimulator::onNewConnection()
{
    while (m_server && m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        if (m_client) {
            // 单门禁点只服务一个上位机连接
            socket->disconnectFromHost();
            socket->deleteLater();
            continue;
        }
        m_client = socket;
        m_buffer.clear();
        m_ackCache.clear();

        connect(m_client, &QTcpSocket::readyRead, this, &DoorSimulator::onClientReadyRead);
        connect(m_client, &QTcpSocket::disconnected, this, &DoorSimulator::onClientDisconnected);

        if (m_heartbeatTimer) {
            m_heartbeatTimer->start();
        }
        emit clientConnected();
        emit logMessage(QStringLiteral("上位机已连接：%1:%2")
                            .arg(m_client->peerAddress().toString())
                            .arg(m_client->peerPort()));

        // 连接建立后立即上报 hello
        QJsonObject payload;
        payload.insert(QStringLiteral("name"), QStringLiteral("1号门禁"));
        payload.insert(QStringLiteral("firmware"), QStringLiteral("sim-1.0.0"));
        payload.insert(QStringLiteral("door_state"), m_doorOpen ? QStringLiteral("open") : QStringLiteral("closed"));
        sendMessage(QStringLiteral("hello"), nextSeq(), payload);
    }
}

void DoorSimulator::onClientDisconnected()
{
    if (!m_client) {
        return;
    }
    m_client->deleteLater();
    m_client = nullptr;
    m_buffer.clear();
    m_ackCache.clear();
    if (m_heartbeatTimer) {
        m_heartbeatTimer->stop();
    }
    emit clientDisconnected();
    emit logMessage(QStringLiteral("上位机连接已断开"));
}

void DoorSimulator::onClientReadyRead()
{
    if (!m_client) {
        return;
    }
    m_buffer.append(m_client->readAll());
    if (m_buffer.size() > Protocol::kMaxFrameSize * 2) {
        m_buffer.clear();
        emit logMessage(QStringLiteral("接收缓冲区溢出，已丢弃未分帧数据"));
        return;
    }

    int newlineIndex = -1;
    while ((newlineIndex = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(newlineIndex).trimmed();
        m_buffer.remove(0, newlineIndex + 1);
        if (line.isEmpty()) {
            continue;
        }
        emit frameReceived(QString::fromUtf8(line));

        ProtocolMessage message;
        QString error;
        if (!Protocol::decode(line, &message, &error)) {
            emit logMessage(QStringLiteral("丢弃非法报文：%1").arg(error));
            continue;
        }
        if (!Protocol::isHostToDevice(message.msgType)) {
            emit logMessage(QStringLiteral("忽略非上位机命令：%1").arg(message.msgType));
            continue;
        }

        // 故障注入：确定性丢包
        if (m_dropNextCommands > 0) {
            --m_dropNextCommands;
            emit logMessage(QStringLiteral("故障注入：丢弃命令 %1（seq=%2）").arg(message.msgType).arg(message.seq));
            continue;
        }
        // 故障注入：随机丢包
        if (m_dropRatePercent > 0 && QRandomGenerator::global()->bounded(100) < m_dropRatePercent) {
            emit logMessage(QStringLiteral("故障注入：随机丢包，丢弃命令 %1（seq=%2）").arg(message.msgType).arg(message.seq));
            continue;
        }

        // 延迟应答不阻塞后续读取
        if (m_responseDelayMs > 0) {
            const int delay = m_responseDelayMs;
            QTimer::singleShot(delay, this, [this, message]() { handleCommand(message); });
        } else {
            handleCommand(message);
        }
    }
}

void DoorSimulator::handleCommand(const ProtocolMessage &message)
{
    // 重复 seq：直接重发上次 ACK，不重复执行开门
    const auto cached = m_ackCache.constFind(message.seq);
    if (cached != m_ackCache.constEnd()) {
        emit logMessage(QStringLiteral("检测到重复 seq=%1（%2），重发缓存 ACK")
                            .arg(message.seq)
                            .arg(message.msgType));
        sendFrame(cached.value());
        return;
    }

    if (message.msgType == QLatin1String("open_door")) {
        if (m_forceErrorCode != 0) {
            respondAck(message, m_forceErrorCode, QStringLiteral("模拟故障：门锁拒绝执行"));
            return;
        }
        m_doorOpen = true;
        respondAck(message, 0, QStringLiteral("门已开启"));
        QJsonObject openState;
        openState.insert(QStringLiteral("state"), QStringLiteral("open"));
        sendMessage(QStringLiteral("door_state"), nextSeq(), openState);

        // 1.5 秒后自动回弹关闭
        QTimer::singleShot(1500, this, [this]() {
            m_doorOpen = false;
            if (m_client) {
                QJsonObject closedState;
                closedState.insert(QStringLiteral("state"), QStringLiteral("closed"));
                sendMessage(QStringLiteral("door_state"), nextSeq(), closedState);
            }
        });
    } else if (message.msgType == QLatin1String("query_status")) {
        respondAck(message, 0, QStringLiteral("ok"));
        QJsonObject state;
        state.insert(QStringLiteral("state"), m_doorOpen ? QStringLiteral("open") : QStringLiteral("closed"));
        state.insert(QStringLiteral("online"), true);
        sendMessage(QStringLiteral("door_state"), nextSeq(), state);
    } else if (message.msgType == QLatin1String("set_config")) {
        respondAck(message, 0, QStringLiteral("配置已更新"));
    } else {
        respondAck(message, 400, QStringLiteral("不支持的命令：%1").arg(message.msgType));
    }
}

void DoorSimulator::respondAck(const ProtocolMessage &command, int code, const QString &text)
{
    const QString deviceId = command.deviceId.isEmpty() ? QString::fromLatin1(kDeviceId) : command.deviceId;
    const QByteArray frame = Protocol::encode(Protocol::makeAck(command.seq, code, text, deviceId));
    m_ackCache.insert(command.seq, frame);
    if (m_ackCache.size() > kAckCacheLimit) {
        m_ackCache.clear();
    }
    sendFrame(frame);
}

void DoorSimulator::sendMessage(const QString &type, quint32 seq, const QJsonObject &payload)
{
    sendFrame(Protocol::encode(Protocol::makeMessage(type, seq, payload, QString::fromLatin1(kDeviceId))));
}

void DoorSimulator::sendFrame(const QByteArray &frame)
{
    if (!m_client || m_client->state() != QAbstractSocket::ConnectedState) {
        return;
    }
    m_client->write(frame);
    m_client->flush();
    emit frameSent(QString::fromUtf8(frame.trimmed()));
}

quint32 DoorSimulator::nextSeq()
{
    return m_nextSeq++;
}

void DoorSimulator::onHeartbeatTick()
{
    if (m_offline || !hasClient()) {
        return;
    }
    QJsonObject payload;
    payload.insert(QStringLiteral("state"), m_doorOpen ? QStringLiteral("open") : QStringLiteral("closed"));
    payload.insert(QStringLiteral("online"), true);
    sendMessage(QStringLiteral("heartbeat"), nextSeq(), payload);
}
