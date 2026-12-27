#include "accessservice.h"

#include "data/dao/persondao.h"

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
