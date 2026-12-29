#include "visitordao.h"

#include "../database.h"

#include <QDateTime>
#include <QRandomGenerator>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char *kSelectColumns =
    "SELECT id, name, phone, host, valid_from, valid_to, status, pass_code, created_at FROM visitor ";
}

const char *VisitorDao::kDateTimeFormat()
{
    return "yyyy-MM-dd HH:mm:ss";
}

QString Visitor::statusText(int status)
{
    switch (status) {
    case 0: return QStringLiteral("待审核");
    case 1: return QStringLiteral("已通过");
    case 2: return QStringLiteral("已拒绝");
    case 3: return QStringLiteral("已过期");
    default: return QStringLiteral("未知");
    }
}

namespace {

Visitor readVisitor(const QSqlQuery &query)
{
    Visitor v;
    v.id = query.value(0).toInt();
    v.name = query.value(1).toString();
    v.phone = query.value(2).toString();
    v.host = query.value(3).toString();
    v.validFrom = query.value(4).toString();
    v.validTo = query.value(5).toString();
    v.status = query.value(6).toInt();
    v.passCode = query.value(7).toString();
    v.createdAt = query.value(8).toString();
    return v;
}

} // namespace

int VisitorDao::expireOverdue()
{
    // 存储格式精确到秒，now 与 valid_to 同为该格式，使用 <= 保证到期当秒即判过期（与界面判定一致）
    const QString now = QDateTime::currentDateTime().toString(QLatin1String(kDateTimeFormat()));
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("UPDATE visitor SET status = 3 WHERE status = 1 AND valid_to <= ?"));
    query.addBindValue(now);
    if (!query.exec()) {
        return 0;
    }
    return qMax(0, query.numRowsAffected());
}

QVector<Visitor> VisitorDao::list(const QString &keyword)
{
    expireOverdue();

    QVector<Visitor> result;
    QSqlQuery query(Database::instance().db());
    const QString trimmed = keyword.trimmed();

    if (trimmed.isEmpty()) {
        query.prepare(QString::fromLatin1(kSelectColumns) + QStringLiteral("ORDER BY id DESC"));
    } else {
        const QString like = QStringLiteral("%") + trimmed + QStringLiteral("%");
        query.prepare(QString::fromLatin1(kSelectColumns)
                      + QStringLiteral("WHERE name LIKE ? OR phone LIKE ? OR host LIKE ? OR pass_code LIKE ? "
                                       "ORDER BY id DESC"));
        query.addBindValue(like);
        query.addBindValue(like);
        query.addBindValue(like);
        query.addBindValue(like);
    }

    if (!query.exec()) {
        return result;
    }
    while (query.next()) {
        result.append(readVisitor(query));
    }
    return result;
}

bool VisitorDao::findById(int id, Visitor *out)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QString::fromLatin1(kSelectColumns) + QStringLiteral("WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec() || !query.next()) {
        return false;
    }
    if (out) {
        *out = readVisitor(query);
    }
    return true;
}

bool VisitorDao::findByPassCode(const QString &passCode, Visitor *out)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QString::fromLatin1(kSelectColumns) + QStringLiteral("WHERE pass_code = ? ORDER BY id DESC LIMIT 1"));
    query.addBindValue(passCode.trimmed());
    if (!query.exec() || !query.next()) {
        return false;
    }
    if (out) {
        *out = readVisitor(query);
    }
    return true;
}

bool VisitorDao::insert(Visitor *visitor, QString *error)
{
    if (!visitor) {
        return false;
    }
    const QString createdAt = QDateTime::currentDateTime().toString(QLatin1String(kDateTimeFormat()));

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO visitor (name, phone, host, valid_from, valid_to, status, pass_code, created_at) "
        "VALUES (?, ?, ?, ?, ?, 0, '', ?)"));
    query.addBindValue(visitor->name);
    query.addBindValue(visitor->phone);
    query.addBindValue(visitor->host);
    query.addBindValue(visitor->validFrom);
    query.addBindValue(visitor->validTo);
    query.addBindValue(createdAt);

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("登记访客失败：%1").arg(query.lastError().text());
        }
        return false;
    }

    visitor->id = query.lastInsertId().toInt();
    visitor->status = 0;
    visitor->passCode.clear();
    visitor->createdAt = createdAt;
    return true;
}

bool VisitorDao::review(int id, bool approved, Visitor *out, QString *error)
{
    Visitor visitor;
    if (!findById(id, &visitor)) {
        if (error) {
            *error = QStringLiteral("访客记录不存在");
        }
        return false;
    }
    if (visitor.status != 0) {
        if (error) {
            *error = QStringLiteral("该预约当前状态为「%1」，只有待审核的预约可以审核")
                         .arg(Visitor::statusText(visitor.status));
        }
        return false;
    }

    QSqlQuery query(Database::instance().db());
    if (approved) {
        const QDateTime now = QDateTime::currentDateTime();
        const QDateTime validTo = QDateTime::fromString(visitor.validTo, QLatin1String(kDateTimeFormat()));
        if (validTo.isValid() && validTo < now) {
            if (error) {
                *error = QStringLiteral("预约时段已结束（%1），无法审核通过").arg(visitor.validTo.left(16));
            }
            return false;
        }
        const QString code = generatePassCode();
        query.prepare(QStringLiteral("UPDATE visitor SET status = 1, pass_code = ? WHERE id = ?"));
        query.addBindValue(code);
        query.addBindValue(id);
    } else {
        query.prepare(QStringLiteral("UPDATE visitor SET status = 2 WHERE id = ?"));
        query.addBindValue(id);
    }

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("审核失败：%1").arg(query.lastError().text());
        }
        return false;
    }

    if (out) {
        findById(id, out);
    }
    return true;
}

bool VisitorDao::passCodeExists(const QString &code)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM visitor WHERE pass_code = ? AND status = 1"));
    query.addBindValue(code);
    if (!query.exec() || !query.next()) {
        return false;
    }
    return query.value(0).toInt() > 0;
}

QString VisitorDao::generatePassCode()
{
    for (int i = 0; i < 100; ++i) {
        const QString code = QString::number(QRandomGenerator::global()->bounded(100000, 1000000));
        if (!passCodeExists(code)) {
            return code;
        }
    }
    return QString::number(QRandomGenerator::global()->bounded(100000, 1000000));
}

int VisitorDao::countActive()
{
    expireOverdue();
    const QString now = QDateTime::currentDateTime().toString(QLatin1String(kDateTimeFormat()));
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM visitor WHERE status = 1 AND valid_from <= ? AND valid_to >= ?"));
    query.addBindValue(now);
    query.addBindValue(now);
    if (!query.exec() || !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}
