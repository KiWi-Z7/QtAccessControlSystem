#include "passrecorddao.h"

#include "../database.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>
#include <QVariantList>

namespace {

const char *kSelectJoined =
    "SELECT r.id, r.subject_type, r.subject_id, r.direction, r.result, r.reason, r.snapshot_path, "
    "       r.device_id, r.ts, "
    "       CASE r.subject_type WHEN 'person' THEN COALESCE(p.name, '') ELSE COALESCE(v.name, '') END AS subject_name, "
    "       CASE r.subject_type WHEN 'person' THEN COALESCE(p.emp_no, '') ELSE '' END AS subject_code "
    "FROM pass_record r "
    "LEFT JOIN person p ON r.subject_type = 'person' AND p.id = r.subject_id "
    "LEFT JOIN visitor v ON r.subject_type = 'visitor' AND v.id = r.subject_id ";

PassRecord readJoinedRecord(const QSqlQuery &query)
{
    PassRecord record;
    record.id = query.value(0).toInt();
    record.subjectType = query.value(1).toString();
    record.subjectId = query.value(2).toInt();
    record.direction = query.value(3).toString();
    record.result = query.value(4).toString();
    record.reason = query.value(5).toString();
    record.snapshotPath = query.value(6).toString();
    record.deviceId = query.value(7).toInt();
    record.ts = query.value(8).toString();
    record.subjectName = query.value(9).toString();
    record.subjectCode = query.value(10).toString();
    return record;
}

} // namespace

bool PassRecordDao::insert(PassRecord *record, QString *error)
{
    if (!record) {
        return false;
    }
    const QString ts = record->ts.isEmpty()
        ? QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
        : record->ts;

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO pass_record (subject_type, subject_id, direction, result, reason, snapshot_path, device_id, ts) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(record->subjectType);
    query.addBindValue(record->subjectId);
    query.addBindValue(record->direction);
    query.addBindValue(record->result);
    query.addBindValue(record->reason);
    query.addBindValue(record->snapshotPath);
    query.addBindValue(record->deviceId);
    query.addBindValue(ts);

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("写入通行记录失败：%1").arg(query.lastError().text());
        }
        return false;
    }

    record->id = query.lastInsertId().toInt();
    record->ts = ts;
    return true;
}

int PassRecordDao::countByRange(const QString &dateFrom, const QString &dateTo, const QString &result)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM pass_record WHERE ts >= ? AND ts <= ? AND result = ?"));
    query.addBindValue(dateFrom);
    query.addBindValue(dateTo);
    query.addBindValue(result);
    if (!query.exec() || !query.next()) {
        return 0;
    }
    return query.value(0).toInt();
}

int PassRecordDao::countToday(const QString &result)
{
    const QDate today = QDate::currentDate();
    const QString from = QDateTime(today, QTime(0, 0, 0)).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    const QString to = QDateTime(today, QTime(23, 59, 59)).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return countByRange(from, to, result);
}

QVector<PassRecord> PassRecordDao::list(const PassRecordFilter &filter)
{
    QVector<PassRecord> result;

    QStringList conditions;
    QVariantList binds;

    if (!filter.dateFrom.isEmpty()) {
        conditions << QStringLiteral("r.ts >= ?");
        binds << filter.dateFrom;
    }
    if (!filter.dateTo.isEmpty()) {
        conditions << QStringLiteral("r.ts <= ?");
        binds << filter.dateTo;
    }
    if (!filter.subjectType.isEmpty()) {
        conditions << QStringLiteral("r.subject_type = ?");
        binds << filter.subjectType;
    }
    if (!filter.result.isEmpty()) {
        conditions << QStringLiteral("r.result = ?");
        binds << filter.result;
    }
    const QString keyword = filter.keyword.trimmed();
    if (!keyword.isEmpty()) {
        const QString like = QStringLiteral("%") + keyword + QStringLiteral("%");
        conditions << QStringLiteral("(p.name LIKE ? OR p.emp_no LIKE ? OR v.name LIKE ? OR r.reason LIKE ?)");
        binds << like << like << like << like;
    }

    QString sql = QString::fromLatin1(kSelectJoined);
    if (!conditions.isEmpty()) {
        sql += QStringLiteral("WHERE ") + conditions.join(QStringLiteral(" AND ")) + QStringLiteral(" ");
    }
    sql += QStringLiteral("ORDER BY r.id DESC");

    QSqlQuery query(Database::instance().db());
    query.prepare(sql);
    for (const QVariant &value : binds) {
        query.addBindValue(value);
    }
    if (!query.exec()) {
        return result;
    }
    while (query.next()) {
        result.append(readJoinedRecord(query));
    }
    return result;
}
