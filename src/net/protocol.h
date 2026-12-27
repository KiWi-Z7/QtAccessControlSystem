#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QByteArray>
#include <QJsonObject>
#include <QMetaType>
#include <QString>
#include <QStringList>

/**
 * 上位机与虚拟门锁之间的单条消息。
 * 统一信封字段：device_id / msg_type / timestamp / seq / payload。
 * 其中 ACK 消息的 payload 约定为 { "code": 0|非0, "msg": "..." }。
 */
struct ProtocolMessage
{
    QString deviceId;
    QString msgType;
    qint64 timestamp = 0;
    quint32 seq = 0;
    QJsonObject payload;
};
Q_DECLARE_METATYPE(ProtocolMessage)

/**
 * JSON 行协议编解码：一行一条消息，以 '\n' 分帧。
 */
class Protocol
{
public:
    static const int kMaxFrameSize = 64 * 1024;

    static QStringList knownTypes();
    static bool isKnownType(const QString &type);
    // 设备 -> 上位机 的消息类型
    static bool isDeviceToHost(const QString &type);
    // 上位机 -> 设备 的消息类型
    static bool isHostToDevice(const QString &type);

    // 编码为紧凑 JSON 并追加 '\n'
    static QByteArray encode(const ProtocolMessage &message);
    // 解码一行；字段缺失 / 类型错误 / 未知消息类型均返回 false 并写入 error
    static bool decode(const QByteArray &line, ProtocolMessage *out, QString *error);

    static ProtocolMessage makeMessage(const QString &type, quint32 seq,
                                       const QJsonObject &payload = QJsonObject(),
                                       const QString &deviceId = QStringLiteral("door-01"));
    static ProtocolMessage makeAck(quint32 seq, int code, const QString &msg,
                                   const QString &deviceId = QStringLiteral("door-01"));
};

#endif // PROTOCOL_H
