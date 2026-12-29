#include "accessservice.h"

#include "data/dao/persondao.h"
#include "data/dao/visitordao.h"

#include <QDateTime>

AccessDecision AccessService::verifyPerson(const QString &empNo, const QString &password)
{
    AccessDecision decision;
    decision.subjectType = QStringLiteral("person");

    const QString trimmedNo = empNo.trimmed();
    if (trimmedNo.isEmpty()) {
        decision.reason = QStringLiteral("工号不能为空");
        return decision;
    }
    if (password.isEmpty()) {
        decision.reason = QStringLiteral("密码不能为空");
        return decision;
    }

    Person person;
    QString reason;
    if (!PersonDao::verify(trimmedNo, password, &person, &reason)) {
        decision.reason = reason;
        // 工号存在时补充显示名，方便记录里看出是谁尝试通行
        Person existing;
        if (PersonDao::findByEmpNo(trimmedNo, &existing)) {
            decision.subjectId = existing.id;
            decision.displayName = QStringLiteral("%1（%2）").arg(existing.name, existing.empNo);
        } else {
            decision.displayName = trimmedNo;
        }
        return decision;
    }

    decision.allowed = true;
    decision.subjectId = person.id;
    decision.displayName = QStringLiteral("%1（%2）").arg(person.name, person.empNo);
    decision.reason = QStringLiteral("核验通过");
    return decision;
}

AccessDecision AccessService::verifyVisitor(const QString &passCode)
{
    AccessDecision decision;
    decision.subjectType = QStringLiteral("visitor");

    const QString code = passCode.trimmed();
    if (code.isEmpty()) {
        decision.reason = QStringLiteral("授权码不能为空");
        return decision;
    }

    // 先把已过期但仍为「已通过」的访客标记为已过期
    VisitorDao::expireOverdue();

    Visitor visitor;
    if (!VisitorDao::findByPassCode(code, &visitor)) {
        decision.displayName = code;
        decision.reason = QStringLiteral("授权码不存在");
        return decision;
    }

    decision.subjectId = visitor.id;
    decision.displayName = QStringLiteral("访客 %1").arg(visitor.name);

    // 预约时间字段为固定格式 yyyy-MM-dd HH:mm:ss（补零），可直接按字符串比较；
    // 与 VisitorDao::expireOverdue 的 valid_to <= now 口径保持一致，避免秒内边界状态不同步
    const QString nowStr = QDateTime::currentDateTime().toString(QLatin1String(VisitorDao::kDateTimeFormat()));

    if (visitor.status == 3 || (!visitor.validTo.isEmpty() && visitor.validTo <= nowStr)) {
        VisitorDao::expireOverdue();
        decision.reason = QStringLiteral("授权码已过期");
        return decision;
    }
    if (visitor.status == 0) {
        decision.reason = QStringLiteral("预约尚未审核通过");
        return decision;
    }
    if (visitor.status == 2) {
        decision.reason = QStringLiteral("预约已被拒绝");
        return decision;
    }
    if (visitor.status != 1) {
        decision.reason = QStringLiteral("授权码无效");
        return decision;
    }
    if (!visitor.validFrom.isEmpty() && visitor.validFrom > nowStr) {
        decision.reason = QStringLiteral("未到预约生效时间（%1 起）").arg(visitor.validFrom.left(16));
        return decision;
    }

    decision.allowed = true;
    decision.reason = QStringLiteral("访客授权有效");
    return decision;
}

int AccessService::recordPass(const AccessDecision &decision, bool allowed, const QString &reason,
                              const QString &snapshotPath, const QString &direction)
{
    PassRecord record;
    record.subjectType = decision.subjectType;
    record.subjectId = decision.subjectId;
    record.direction = direction;
    record.result = allowed ? QStringLiteral("allow") : QStringLiteral("deny");
    record.reason = reason;
    record.snapshotPath = snapshotPath;

    QString error;
    if (!PassRecordDao::insert(&record, &error)) {
        return -1;
    }
    return record.id;
}
