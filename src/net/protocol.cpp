#include "protocol.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <cmath>

QStringList Protocol::knownTypes()
{
    return QStringList{
        QStringLiteral("hello"),
        QStringLiteral("heartbeat"),
        QStringLiteral("door_state"),
        QStringLiteral("access_result"),
        QStringLiteral("ack"),
        QStringLiteral("open_door"),
        QStringLiteral("query_status"),
        QStringLiteral("set_config")
    };
}

bool Protocol::isKnownType(const QString &type)
{
    return knownTypes().contains(type);
}

bool Protocol::isDeviceToHost(const QString &type)
{
    return type == QLatin1String("hello")
        || type == QLatin1String("heartbeat")
        || type == QLatin1String("door_state")
        || type == QLatin1String("access_result")
        || type == QLatin1String("ack");
}

bool Protocol::isHostToDevice(const QString &type)
{
    return type == QLatin1String("open_door")
        || type == QLatin1String("query_status")
        || type == QLatin1String("set_config");
}

QByteArray Protocol::encode(const ProtocolMessage &message)
{
    QJsonObject root;
    root.insert(QStringLiteral("device_id"), message.deviceId);
    root.insert(QStringLiteral("msg_type"), message.msgType);
    root.insert(QStringLiteral("timestamp"), static_cast<double>(message.timestamp > 0
                                                     ? message.timestamp
                                                     : QDateTime::currentMSecsSinceEpoch()));
    root.insert(QStringLiteral("seq"), static_cast<double>(message.seq));
    root.insert(QStringLiteral("payload"), message.payload);

    QByteArray frame = QJsonDocument(root).toJson(QJsonDocument::Compact);
    frame.append('\n');
    return frame;
}

bool Protocol::decode(const QByteArray &line, ProtocolMessage *out, QString *error)
{
    auto fail = [error](const QString &reason) {
        if (error) {
            *error = reason;
        }
        return false;
    };

    const QByteArray trimmed = line.trimmed();
    if (trimmed.isEmpty()) {
        return fail(QStringLiteral("空报文"));
    }
    if (trimmed.size() > kMaxFrameSize) {
        return fail(QStringLiteral("报文超过最大长度限制"));
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(trimmed, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        return fail(QStringLiteral("JSON 解析失败：%1（偏移 %2）").arg(parseError.errorString()).arg(parseError.offset));
    }
    if (!doc.isObject()) {
        return fail(QStringLiteral("报文根节点必须是 JSON 对象"));
    }
    const QJsonObject root = doc.object();

    // device_id：必填非空字符串
    const QJsonValue deviceIdValue = root.value(QStringLiteral("device_id"));
    if (!deviceIdValue.isString() || deviceIdValue.toString().trimmed().isEmpty()) {
        return fail(QStringLiteral("缺少或非法字段 device_id"));
    }

    // msg_type：必填且必须是已知类型
    const QJsonValue msgTypeValue = root.value(QStringLiteral("msg_type"));
    if (!msgTypeValue.isString() || msgTypeValue.toString().isEmpty()) {
        return fail(QStringLiteral("缺少或非法字段 msg_type"));
    }
    const QString msgType = msgTypeValue.toString();
    if (!isKnownType(msgType)) {
        return fail(QStringLiteral("未知消息类型：%1").arg(msgType));
    }

    // timestamp：必填非负数值
    const QJsonValue tsValue = root.value(QStringLiteral("timestamp"));
    if (!tsValue.isDouble() || tsValue.toDouble() < 0) {
        return fail(QStringLiteral("缺少或非法字段 timestamp"));
    }

    // seq：必填非负整数，且不超过 32 位无符号范围
    const QJsonValue seqValue = root.value(QStringLiteral("seq"));
    if (!seqValue.isDouble()) {
        return fail(QStringLiteral("缺少或非法字段 seq"));
    }
    const double seqDouble = seqValue.toDouble();
    if (seqDouble < 0 || seqDouble > 4294967295.0 || std::floor(seqDouble) != seqDouble) {
        return fail(QStringLiteral("seq 必须是非负整数"));
    }

    // payload：可省略，若存在必须是对象
    QJsonObject payload;
    if (root.contains(QStringLiteral("payload"))) {
        const QJsonValue payloadValue = root.value(QStringLiteral("payload"));
        if (!payloadValue.isObject()) {
            return fail(QStringLiteral("非法字段 payload，必须是对象"));
        }
        payload = payloadValue.toObject();
    }

    if (out) {
        out->deviceId = deviceIdValue.toString();
        out->msgType = msgType;
        out->timestamp = static_cast<qint64>(tsValue.toDouble());
        out->seq = static_cast<quint32>(seqDouble);
        out->payload = payload;
    }
    return true;
}

ProtocolMessage Protocol::makeMessage(const QString &type, quint32 seq,
                                      const QJsonObject &payload, const QString &deviceId)
{
    ProtocolMessage message;
    message.deviceId = deviceId;
    message.msgType = type;
    message.timestamp = QDateTime::currentMSecsSinceEpoch();
    message.seq = seq;
    message.payload = payload;
    return message;
}

ProtocolMessage Protocol::makeAck(quint32 seq, int code, const QString &msg, const QString &deviceId)
{
    QJsonObject payload;
    payload.insert(QStringLiteral("code"), code);
    payload.insert(QStringLiteral("msg"), msg);
    return makeMessage(QStringLiteral("ack"), seq, payload, deviceId);
}
