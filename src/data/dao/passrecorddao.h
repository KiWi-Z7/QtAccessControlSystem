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

    // 以下字段由 list() 联表补全，仅用于展示
    QString subjectName;   // 人员姓名 / 访客姓名
    QString subjectCode;   // 人员工号（访客为空）
};

/**
 * 通行记录筛选条件，空字符串表示不限。
 */
struct PassRecordFilter
{
    QString dateFrom;      // yyyy-MM-dd HH:mm:ss
    QString dateTo;        // yyyy-MM-dd HH:mm:ss
    QString subjectType;   // person / visitor
    QString result;        // allow / deny
    QString keyword;       // 姓名 / 工号 / 原因 模糊匹配
};

/**
 * 通行记录表 DAO。
 */
class PassRecordDao
{
public:
    // 插入一条通行记录，成功回填 id 与 ts
    static bool insert(PassRecord *record, QString *error = nullptr);

    // 按条件查询（联表补全姓名、工号），按时间倒序
    static QVector<PassRecord> list(const PassRecordFilter &filter = PassRecordFilter());

    // 指定时间段内某结果的通行次数（result：allow / deny）
    static int countByRange(const QString &dateFrom, const QString &dateTo, const QString &result);

    // 今日某结果的通行次数（看板统计用）
    static int countToday(const QString &result);
};

#endif // PASSRECORDDAO_H
