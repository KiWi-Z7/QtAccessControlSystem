#include "alertdao.h"

#include "../database.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

QString Alert::levelText(const QString &level)
{
    if (level == QLatin1String("error")) {
        return QStringLiteral("错误");
    }
    if (level == QLatin1String("warning")) {
        return QStringLiteral("警告");
    }
    return QStringLiteral("信息");
}

bool AlertDao::add(const QString &level, const QString &type, const QString &message, Alert *out)
{
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("INSERT INTO alert (level, type, message, ts, acked) VALUES (?, ?, ?, ?, 0)"));
    query.addBindValue(level);
    query.addBindValue(type);
    query.addBindValue(message);
    query.addBindValue(ts);

    if (!query.exec()) {
        return false;
    }
    if (out) {
        out->id = query.lastInsertId().toInt();
        out->level = level;
        out->type = type;
        out->message = message;
        out->ts = ts;
        out->acked = false;
    }
    return true;
}

QVector<Alert> AlertDao::list(int limit)
{
    QVector<Alert> result;
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "SELECT id, level, type, message, ts, acked FROM alert ORDER BY id DESC LIMIT ?"));
    query.addBindValue(qMax(1, limit));
    if (!query.exec()) {
        return result;
    }
    while (query.next()) {
        Alert alert;
        alert.id = query.value(0).toInt();
        alert.level = query.value(1).toString();
        alert.type = query.value(2).toString();
        alert.message = query.value(3).toString();
        alert.ts = query.value(4).toString();
        alert.acked = query.value(5).toInt() != 0;
        result.append(alert);
    }
    return result;
}

bool AlertDao::acknowledge(int id)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("UPDATE alert SET acked = 1 WHERE id = ?"));
    query.addBindValue(id);
    return query.exec();
}

int AlertDao::acknowledgeAll()
{
    QSqlQuery query(Database::instance().db());
    if (!query.exec(QStringLiteral("UPDATE alert SET acked = 1 WHERE acked = 0"))) {
        return 0;
    }
    return qMax(0, query.numRowsAffected());
}

int AlertDao::unackedCount()
{
    QSqlQuery query(Database::instance().db());
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM alert WHERE acked = 0")) || !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}
