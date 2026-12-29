#ifndef VISITORDAO_H
#define VISITORDAO_H

#include <QString>
#include <QVector>

struct Visitor
{
    int id = 0;
    QString name;
    QString phone;
    QString host;
    QString validFrom;   // yyyy-MM-dd HH:mm:ss
    QString validTo;     // yyyy-MM-dd HH:mm:ss
    int status = 0;      // 0 待审核 1 已通过 2 已拒绝 3 已过期
    QString passCode;    // 临时授权码（审核通过后生成）
    QString createdAt;

    static QString statusText(int status);
};

/**
 * 访客表 DAO：登记、审核、临时授权码生成与过期失效。
 */
class VisitorDao
{
public:
    static const char *kDateTimeFormat();

    // 将所有已通过但超过有效期的访客标记为已过期，返回更新条数
    static int expireOverdue();

    static QVector<Visitor> list(const QString &keyword = QString());
    static bool findById(int id, Visitor *out);
    static bool findByPassCode(const QString &passCode, Visitor *out);
    static bool insert(Visitor *visitor, QString *error = nullptr);

    // 审核：approved=true 生成临时授权码并置为已通过；false 置为已拒绝
    static bool review(int id, bool approved, Visitor *out = nullptr, QString *error = nullptr);

    // 生成不与现有有效授权码重复的 6 位数字授权码
    static QString generatePassCode();

    // 当前处于有效期内（已通过且在生效时间内）的访客数量
    static int countActive();

private:
    static bool passCodeExists(const QString &code);
};

#endif // VISITORDAO_H
