#include "devicedao.h"

#include "../database.h"

#include <QDateTime>
#include <QSqlQuery>
#include <QVariant>

bool DeviceDao::setOnline(int deviceId, bool online)
{
    QSqlQuery query(Database::instance().db());
    if (online) {
        const QString now = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        query.prepare(QStringLiteral("UPDATE device SET online = 1, last_seen = ? WHERE id = ?"));
        query.addBindValue(now);
        query.addBindValue(deviceId);
    } else {
        query.prepare(QStringLiteral("UPDATE device SET online = 0 WHERE id = ?"));
        query.addBindValue(deviceId);
    }
    return query.exec();
}

QString DeviceDao::lastSeen(int deviceId)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("SELECT last_seen FROM device WHERE id = ?"));
    query.addBindValue(deviceId);
    if (!query.exec() || !query.next()) {
        return QString();
    }
    return query.value(0).toString();
}
