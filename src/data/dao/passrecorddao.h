#ifndef PASSRECORDDAO_H
#define PASSRECORDDAO_H

#include <QString>
#include <QVector>

struct PassRecord
{
    int id = 0;
    QString subjectType;   // person / visitor
    int subjectId = 0;
    QString direction = QStringLiteral("in"); // in / out
    QString result;        // allow / deny
    QString reason;
    QString snapshotPath;
    int deviceId = 1;
    QString ts;
};

/**
 * 通行记录表 DAO。
 */
class PassRecordDao
{
public:
    // 插入一条通行记录，成功回填 id 与 ts
    static bool insert(PassRecord *record, QString *error = nullptr);
};

#endif // PASSRECORDDAO_H
