#include "devicelink.h"

#include <QDateTime>
#include <QJsonValue>
#include <QTcpSocket>
#include <QTimer>

namespace {
const int kReconnectIntervalMs = 1500;
}

DeviceLink::DeviceLink(QObject *parent)
    : QObject(parent)
{
}

DeviceLink::~DeviceLink()
{
    failAllPending(QStringLiteral("程序退出"));
    if (m_socket && m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
    }
}

bool DeviceLink::isConnected() const
{
    return m_socket && m_socket->state() == QAbstractSocket::ConnectedState;
}

bool DeviceLink::isDeviceOnline() const
{
    return m_deviceOnline;
}

QString DeviceLink::deviceId() const
{
    return m_deviceId;
}

QString DeviceLink::host() const
{
    return m_host;
}

quint16 DeviceLink::port() const
{
    return m_port;
}

void DeviceLink::ensureInitialized()
{
    if (m_socket) {
        return;
    }
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &DeviceLink::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &DeviceLink::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &DeviceLink::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error), this, &DeviceLink::onSocketError);

    m_watchdog = new QTimer(this);
    m_watchdog->setInterval(500);
    connect(m_watchdog, &QTimer::timeout, this, &DeviceLink::onWatchdogTick);
    m_watchdog->start();

    m_reconnectTimer = new QTimer(this);
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &DeviceLink::onReconnectTimeout);
}

void DeviceLink::connectToDevice(const QString &host, quint16 port)
{
    ensureInitialized();
    m_host = host;
    m_port = port;
    m_autoReconnect = true;
    if (m_reconnectTimer) {
        m_reconnectTimer->stop();
    }
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->abort();
    }
    m_buffer.clear();
    m_seenDeviceSeqs.clear();
    if (m_deviceOnline) {
        setDeviceOnline(false);
    }
    m_socket->connectToHost(host, port);
}

void DeviceLink::disconnectFromDevice()
{
    ensureInitialized();
    m_autoReconnect = false;
    m_host.clear();
    if (m_reconnectTimer) {
        m_reconnectTimer->stop();
    }
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
    }
    failAllPending(QStringLiteral("已主动断开连接"));
    if (m_deviceOnline) {
        setDeviceOnline(false);
    }
}

void DeviceLink::setCommandTimeoutMs(int ms)
{
    m_commandTimeoutMs = qMax(100, ms);
}

void DeviceLink::setMaxRetries(int retries)
{
    m_maxRetries = qMax(0, retries);
}

void DeviceLink::setHeartbeatTimeoutMs(int ms)
{
    m_heartbeatTimeoutMs = qMax(500, ms);
}

quint32 DeviceLink::sendCommand(const QString &msgType, const QJsonObject &payload)
{
    ensureInitialized();
    const quint32 seq = m_nextSeq++;
    if (!isConnected()) {
        emit commandFailed(seq, QStringLiteral("设备未连接"));
        return seq;
    }

    const ProtocolMessage message = Protocol::makeMessage(msgType, seq, payload, m_deviceId);
    const QByteArray frame = Protocol::encode(message);

    PendingCommand *cmd = new PendingCommand;
    cmd->seq = seq;
    cmd->msgType = msgType;
    cmd->frame = frame;
    cmd->retries = 0;
    cmd->timer = new QTimer(this);
    cmd->timer->setSingleShot(true);
    connect(cmd->timer, &QTimer::timeout, this, [this, seq]() { onCommandTimeout(seq); });
    m_pending.insert(seq, cmd);
    cmd->timer->start(m_commandTimeoutMs);

    emit commandDispatched(seq, msgType);
    sendFrame(frame);
    return seq;
}

void DeviceLink::onConnected()
{
    m_buffer.clear();
    m_seenDeviceSeqs.clear();
    emit connectedChanged(true);
    emit logMessage(QStringLiteral("已连接门禁设备 %1:%2").arg(m_host).arg(m_port));
}

void DeviceLink::onDisconnected()
{
    failAllPending(QStringLiteral("连接已断开"));
    m_seenDeviceSeqs.clear();
    m_buffer.clear();
    if (m_deviceOnline) {
        setDeviceOnline(false);
    }
    emit connectedChanged(false);
    if (m_autoReconnect && !m_host.isEmpty()) {
        emit logMessage(QStringLiteral("与门禁设备断开，%1 ms 后重连").arg(kReconnectIntervalMs));
        scheduleReconnect();
    }
}

void DeviceLink::onSocketError()
{
    const QString detail = m_socket ? m_socket->errorString() : QStringLiteral("未知错误");
    emit connectionError(detail);
    emit logMessage(QStringLiteral("通信异常：%1").arg(detail));
    if (m_socket && m_socket->state() == QAbstractSocket::UnconnectedState
        && m_autoReconnect && !m_host.isEmpty()) {
        scheduleReconnect();
    }
}

void DeviceLink::scheduleReconnect()
{
    if (m_reconnectTimer && !m_reconnectTimer->isActive()) {
        m_reconnectTimer->start(kReconnectIntervalMs);
    }
}

void DeviceLink::onReconnectTimeout()
{
    if (!m_autoReconnect || m_host.isEmpty() || !m_socket) {
        return;
    }
    if (m_socket->state() == QAbstractSocket::UnconnectedState) {
        m_socket->connectToHost(m_host, m_port);
    }
}

void DeviceLink::onReadyRead()
{
    if (!m_socket) {
        return;
    }
    m_buffer.append(m_socket->readAll());
    if (m_buffer.size() > Protocol::kMaxFrameSize * 2) {
        m_buffer.clear();
        emit logMessage(QStringLiteral("通信接收缓冲区溢出，已丢弃未分帧数据"));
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
        handleLine(line);
    }
}

void DeviceLink::handleLine(const QByteArray &line)
{
    ProtocolMessage message;
    QString error;
    if (!Protocol::decode(line, &message, &error)) {
        emit invalidFrameReceived(QString::fromUtf8(line), error);
        emit logMessage(QStringLiteral("丢弃非法报文：%1").arg(error));
        return;
    }
    processMessage(message);
}

void DeviceLink::processMessage(const ProtocolMessage &message)
{
    refreshActivity();

    if (message.msgType == QLatin1String("ack")) {
        const auto it = m_pending.find(message.seq);
        if (it == m_pending.end()) {
            emit duplicateIgnored(message.seq, message.msgType);
            emit logMessage(QStringLiteral("收到重复或未知 ACK（seq=%1），已丢弃").arg(message.seq));
            return;
        }
        PendingCommand *cmd = it.value();
        if (cmd->timer) {
            cmd->timer->stop();
            cmd->timer->deleteLater();
        }
        delete cmd;
        m_pending.erase(it);

        const int code = message.payload.value(QStringLiteral("code")).toInt(-1);
        const QString text = message.payload.value(QStringLiteral("msg")).toString();
        emit commandAcked(message.seq, code, text);
        return;
    }

    // 设备主动上报的消息按设备侧 seq 去重
    if (m_seenDeviceSeqs.contains(message.seq)) {
        emit duplicateIgnored(message.seq, message.msgType);
        emit logMessage(QStringLiteral("检测到重复 seq=%1（%2），已丢弃").arg(message.seq).arg(message.msgType));
        return;
    }
    m_seenDeviceSeqs.insert(message.seq);

    if (!message.deviceId.isEmpty()) {
        m_deviceId = message.deviceId;
    }
    emit messageReceived(message);
}

void DeviceLink::onCommandTimeout(quint32 seq)
{
    const auto it = m_pending.find(seq);
    if (it == m_pending.end()) {
        return;
    }
    PendingCommand *cmd = it.value();
    if (cmd->retries < m_maxRetries) {
        ++cmd->retries;
        emit logMessage(QStringLiteral("命令 %1（seq=%2）%3 ms 内未收到 ACK，第 %4 次重试")
                            .arg(cmd->msgType)
                            .arg(seq)
                            .arg(m_commandTimeoutMs)
                            .arg(cmd->retries));
        sendFrame(cmd->frame);
        cmd->timer->start(m_commandTimeoutMs);
        return;
    }

    const QString type = cmd->msgType;
    const int retries = cmd->retries;
    if (cmd->timer) {
        cmd->timer->stop();
        cmd->timer->deleteLater();
    }
    delete cmd;
    m_pending.erase(it);

    emit commandFailed(seq, QStringLiteral("设备响应超时（已重试 %1 次）").arg(retries));
    emit logMessage(QStringLiteral("命令 %1（seq=%2）失败：重试 %3 次后仍无 ACK").arg(type).arg(seq).arg(retries));
}

void DeviceLink::failAllPending(const QString &reason)
{
    const QList<quint32> keys = m_pending.keys();
    for (quint32 seq : keys) {
        PendingCommand *cmd = m_pending.take(seq);
        if (!cmd) {
            continue;
        }
        if (cmd->timer) {
            cmd->timer->stop();
            cmd->timer->deleteLater();
        }
        delete cmd;
        emit commandFailed(seq, reason);
    }
}

void DeviceLink::refreshActivity()
{
    m_lastActivityMs = QDateTime::currentMSecsSinceEpoch();
    if (!m_deviceOnline && isConnected()) {
        setDeviceOnline(true);
    }
}

void DeviceLink::setDeviceOnline(bool online)
{
    if (m_deviceOnline == online) {
        return;
    }
    m_deviceOnline = online;
    emit deviceOnlineChanged(online);
}

void DeviceLink::onWatchdogTick()
{
    if (!isConnected() || !m_deviceOnline) {
        return;
    }
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_lastActivityMs > m_heartbeatTimeoutMs) {
        setDeviceOnline(false);
        emit heartbeatTimeout();
        emit logMessage(QStringLiteral("超过 %1 ms 未收到设备消息，判定设备离线").arg(m_heartbeatTimeoutMs));
    }
}

void DeviceLink::sendFrame(const QByteArray &frame)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState) {
        return;
    }
    m_socket->write(frame);
    m_socket->flush();
    emit frameSent(QString::fromUtf8(frame.trimmed()));
}
