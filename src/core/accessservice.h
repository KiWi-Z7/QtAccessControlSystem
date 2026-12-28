#ifndef ACCESSSERVICE_H
#define ACCESSSERVICE_H

#include "data/dao/passrecorddao.h"

#include <QString>

/**
 * 一次核验的判定结果。
 */
struct AccessDecision
{
    bool allowed = false;
    QString subjectType;   // person / visitor
    int subjectId = 0;
    QString displayName;   // 例如：张三（E1001） / 访客 李四
    QString reason;        // 允许时的说明 / 拒绝原因
};

/**
 * 门禁业务服务：身份核验与通行记录落库。
 */
class AccessService
{
public:
    // 员工核验：工号 + 密码
    static AccessDecision verifyPerson(const QString &empNo, const QString &password);

    // 访客核验：临时授权码（校验审核状态与有效期）
    static AccessDecision verifyVisitor(const QString &passCode);

    // 将最终判定写入通行记录表，成功返回记录 id，失败返回 -1
    static int recordPass(const AccessDecision &decision, bool allowed, const QString &reason,
                          const QString &snapshotPath, const QString &direction = QStringLiteral("in"));
};

#endif // ACCESSSERVICE_H
