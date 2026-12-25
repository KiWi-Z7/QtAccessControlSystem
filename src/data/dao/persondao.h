#ifndef PERSONDAO_H
#define PERSONDAO_H

#include <QString>
#include <QVector>

struct Person
{
    int id = 0;
    QString empNo;
    QString name;
    QString dept;
    QString role;
    QString salt;
    QString hash;
    QString photoPath;
    int status = 1; // 1 启用，0 停用
    QString createdAt;
};

/**
 * 人员表 DAO：封装 person 表的增删改查与凭据校验。
 */
class PersonDao
{
public:
    // 按关键字模糊搜索工号/姓名/部门，keyword 为空返回全部
    static QVector<Person> list(const QString &keyword = QString());
    static bool findById(int id, Person *out);
    static bool findByEmpNo(const QString &empNo, Person *out);
    static bool empNoExists(const QString &empNo, int excludeId = -1);

    // 新增人员：password 为明文，入库前加盐哈希
    static bool insert(Person *person, const QString &password, QString *error = nullptr);
    // 更新人员：newPassword 为空表示不修改密码
    static bool update(Person *person, const QString &newPassword, QString *error = nullptr);
    static bool setStatus(int id, int status, QString *error = nullptr);

    // 门禁核验：工号 + 密码，成功返回 true 并带出人员信息
    static bool verify(const QString &empNo, const QString &password, Person *out, QString *reason = nullptr);
};

#endif // PERSONDAO_H
