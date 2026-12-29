#include "core/accessservice.h"
#include "core/recordservice.h"
#include "data/database.h"
#include "data/dao/persondao.h"
#include "data/dao/visitordao.h"

#include <QDateTime>
#include <QThread>

#include <QCoreApplication>
#include <QFile>
#include <QSqlQuery>
#include <QVariant>
#include <cstdio>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QFile::remove(QStringLiteral("test.db"));
    if (!Database::instance().open(QStringLiteral("test.db"))) {
        std::fprintf(stdout, "open failed\n");
        return 1;
    }

    Person p;
    p.empNo = QStringLiteral("E1001");
    p.name = QStringLiteral("张三");
    p.dept = QStringLiteral("技术部");
    p.role = QStringLiteral("员工");
    PersonDao::insert(&p, QStringLiteral("1234"), nullptr);

    AccessDecision ok = AccessService::verifyPerson(QStringLiteral("E1001"), QStringLiteral("1234"));
    std::fprintf(stdout, "allow: allowed=%d id=%d name=%s reason=%s\n",
                 ok.allowed, ok.subjectId, ok.displayName.toUtf8().constData(), ok.reason.toUtf8().constData());

    AccessDecision badPwd = AccessService::verifyPerson(QStringLiteral("E1001"), QStringLiteral("9999"));
    std::fprintf(stdout, "badpwd: allowed=%d id=%d name=%s reason=%s\n",
                 badPwd.allowed, badPwd.subjectId, badPwd.displayName.toUtf8().constData(), badPwd.reason.toUtf8().constData());

    AccessDecision noUser = AccessService::verifyPerson(QStringLiteral("E9999"), QStringLiteral("1234"));
    std::fprintf(stdout, "nouser: allowed=%d name=%s reason=%s\n",
                 noUser.allowed, noUser.displayName.toUtf8().constData(), noUser.reason.toUtf8().constData());

    AccessDecision empty = AccessService::verifyPerson(QStringLiteral(""), QStringLiteral(""));
    std::fprintf(stdout, "empty: allowed=%d reason=%s\n", empty.allowed, empty.reason.toUtf8().constData());

    int id1 = AccessService::recordPass(ok, true, QStringLiteral("门已开启"), QStringLiteral("D:/snap1.png"));
    int id2 = AccessService::recordPass(badPwd, false, badPwd.reason, QStringLiteral("D:/snap2.png"));
    std::fprintf(stdout, "record ids: %d %d\n", id1, id2);

    QSqlQuery q(Database::instance().db());
    q.exec(QStringLiteral("SELECT subject_type, subject_id, result, reason, snapshot_path, device_id FROM pass_record ORDER BY id"));
    while (q.next()) {
        std::fprintf(stdout, "row: %s|%d|%s|%s|%s|%d\n",
                     q.value(0).toString().toUtf8().constData(),
                     q.value(1).toInt(),
                     q.value(2).toString().toUtf8().constData(),
                     q.value(3).toString().toUtf8().constData(),
                     q.value(4).toString().toUtf8().constData(),
                     q.value(5).toInt());
    }
    // ================= 访客核验 =================
    const QString fmt = QLatin1String(VisitorDao::kDateTimeFormat());
    const QDateTime now = QDateTime::currentDateTime();

    auto addVisitor = [&](const QString &name, const QDateTime &from, const QDateTime &to) {
        Visitor v;
        v.name = name;
        v.phone = QStringLiteral("13800000000");
        v.host = QStringLiteral("张三");
        v.validFrom = from.toString(fmt);
        v.validTo = to.toString(fmt);
        VisitorDao::insert(&v, nullptr);
        return v;
    };

    // 1) 待审核 → 审核通过 → 有效
    Visitor v1 = addVisitor(QStringLiteral("访客甲"), now.addSecs(-3600), now.addSecs(3600));
    AccessDecision p0 = AccessService::verifyVisitor(QStringLiteral("000000"));
    std::fprintf(stdout, "visitor nonexist: allowed=%d reason=%s\n", p0.allowed, p0.reason.toUtf8().constData());
    Visitor r1;
    VisitorDao::review(v1.id, true, &r1, nullptr);
    std::fprintf(stdout, "v1 approved: status=%d code=%s\n", r1.status, r1.passCode.toUtf8().constData());
    AccessDecision ok1 = AccessService::verifyVisitor(r1.passCode);
    std::fprintf(stdout, "v1 verify: allowed=%d name=%s reason=%s\n", ok1.allowed,
                 ok1.displayName.toUtf8().constData(), ok1.reason.toUtf8().constData());

    // 2) 待审核
    Visitor v2 = addVisitor(QStringLiteral("访客乙"), now.addSecs(-600), now.addSecs(3600));
    std::fprintf(stdout, "v2 pending: status=%d reviewRejected?\n", v2.status);
    AccessDecision r2 = AccessService::verifyVisitor(QStringLiteral("999999"));
    std::fprintf(stdout, "v2 verify(code random): allowed=%d reason=%s\n", r2.allowed, r2.reason.toUtf8().constData());

    // 3) 已拒绝
    Visitor v3 = addVisitor(QStringLiteral("访客丙"), now.addSecs(-600), now.addSecs(3600));
    VisitorDao::review(v3.id, false, nullptr, nullptr);
    Visitor chk3;
    VisitorDao::findById(v3.id, &chk3);
    std::fprintf(stdout, "v3 rejected: status=%d\n", chk3.status);

    // 4) 已过期：有效期只剩 1 秒，审核通过后等待过期
    Visitor v4 = addVisitor(QStringLiteral("访客丁"), now.addSecs(-600), now.addSecs(2));
    Visitor r4;
    QString err4;
    bool ok4 = VisitorDao::review(v4.id, true, &r4, &err4);
    std::fprintf(stdout, "v4 approve: ok=%d code=%s err=%s\n", ok4, r4.passCode.toUtf8().constData(), err4.toUtf8().constData());
    QThread::msleep(2600);
    AccessDecision ex4 = AccessService::verifyVisitor(r4.passCode);
    std::fprintf(stdout, "v4 expired: allowed=%d reason=%s\n", ex4.allowed, ex4.reason.toUtf8().constData());
    Visitor chk4;
    VisitorDao::findById(v4.id, &chk4);
    std::fprintf(stdout, "v4 status after check=%d (3=已过期)\n", chk4.status);

    // 5) 未到生效时间
    Visitor v5 = addVisitor(QStringLiteral("访客戊"), now.addSecs(3600), now.addSecs(7200));
    Visitor r5;
    VisitorDao::review(v5.id, true, &r5, nullptr);
    AccessDecision fu5 = AccessService::verifyVisitor(r5.passCode);
    std::fprintf(stdout, "v5 future: allowed=%d reason=%s\n", fu5.allowed, fu5.reason.toUtf8().constData());

    // ================= 通行记录筛选与导出 =================
    QVector<PassRecord> all = PassRecordDao::list();
    std::fprintf(stdout, "records all=%d first=%s/%s/%s/%s\n", all.size(),
                 all.value(0).subjectName.toUtf8().constData(),
                 all.value(0).subjectCode.toUtf8().constData(),
                 all.value(0).result.toUtf8().constData(),
                 all.value(0).reason.toUtf8().constData());
    PassRecordFilter fDeny;
    fDeny.result = QStringLiteral("deny");
    std::fprintf(stdout, "filter deny=%d allow=%d\n", PassRecordDao::list(fDeny).size(),
                 PassRecordDao::list(PassRecordFilter{QString(), QString(), QString(), QStringLiteral("allow"), QString()}).size());
    PassRecordFilter fKw;
    fKw.keyword = QStringLiteral("张");
    std::fprintf(stdout, "filter keyword 张=%d\n", PassRecordDao::list(fKw).size());
    PassRecordFilter fType;
    fType.subjectType = QStringLiteral("person");
    std::fprintf(stdout, "filter type person=%d\n", PassRecordDao::list(fType).size());
    PassRecordFilter fTime;
    fTime.dateFrom = QStringLiteral("2000-01-01 00:00:00");
    fTime.dateTo = QStringLiteral("2000-01-02 00:00:00");
    std::fprintf(stdout, "filter time old=%d\n", PassRecordDao::list(fTime).size());

    QString csvErr;
    bool csvOk = RecordService::exportCsv(QStringLiteral("out.csv"), all, &csvErr);
    std::fprintf(stdout, "export csv ok=%d err=%s\n", csvOk, csvErr.toUtf8().constData());
    QFile csvFile(QStringLiteral("out.csv"));
    if (csvFile.open(QIODevice::ReadOnly)) {
        const QString content = QString::fromUtf8(csvFile.readAll());
        std::fprintf(stdout, "csv content:\n%s\n", content.toUtf8().constData());
    }

    Database::instance().close();
    return 0;
}
