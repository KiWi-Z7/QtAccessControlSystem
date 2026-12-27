#include "passrecorddao.h"

#include "../database.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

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
