#include "persondao.h"

#include "../database.h"
#include "../passwordutil.h"

#include <QDateTime>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

const char *kSelectColumns =
    "SELECT id, emp_no, name, dept, role, pwd_salt, pwd_hash, photo_path, status, created_at FROM person ";

Person readPerson(const QSqlQuery &query)
{
    Person p;
    p.id = query.value(0).toInt();
    p.empNo = query.value(1).toString();
    p.name = query.value(2).toString();
    p.dept = query.value(3).toString();
    p.role = query.value(4).toString();
    p.salt = query.value(5).toString();
    p.hash = query.value(6).toString();
    p.photoPath = query.value(7).toString();
    p.status = query.value(8).toInt();
    p.createdAt = query.value(9).toString();
    return p;
}

} // namespace

QVector<Person> PersonDao::list(const QString &keyword)
{
    QVector<Person> result;
    QSqlQuery query(Database::instance().db());
    const QString trimmed = keyword.trimmed();

    if (trimmed.isEmpty()) {
        query.prepare(QString::fromLatin1(kSelectColumns) + QStringLiteral("ORDER BY id DESC"));
    } else {
        const QString like = QStringLiteral("%") + trimmed + QStringLiteral("%");
        query.prepare(QString::fromLatin1(kSelectColumns)
                      + QStringLiteral("WHERE emp_no LIKE ? OR name LIKE ? OR dept LIKE ? ORDER BY id DESC"));
        query.addBindValue(like);
        query.addBindValue(like);
        query.addBindValue(like);
    }

    if (!query.exec()) {
        return result;
    }
    while (query.next()) {
        result.append(readPerson(query));
    }
    return result;
}

bool PersonDao::findById(int id, Person *out)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QString::fromLatin1(kSelectColumns) + QStringLiteral("WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec() || !query.next()) {
        return false;
    }
    if (out) {
        *out = readPerson(query);
    }
    return true;
}

bool PersonDao::findByEmpNo(const QString &empNo, Person *out)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QString::fromLatin1(kSelectColumns) + QStringLiteral("WHERE emp_no = ?"));
    query.addBindValue(empNo);
    if (!query.exec() || !query.next()) {
        return false;
    }
    if (out) {
        *out = readPerson(query);
    }
    return true;
}

bool PersonDao::empNoExists(const QString &empNo, int excludeId)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM person WHERE emp_no = ? AND id <> ?"));
    query.addBindValue(empNo);
    query.addBindValue(excludeId);
    if (!query.exec() || !query.next()) {
        return false;
    }
    return query.value(0).toInt() > 0;
}

bool PersonDao::insert(Person *person, const QString &password, QString *error)
{
    if (!person) {
        return false;
    }
    if (empNoExists(person->empNo)) {
        if (error) {
            *error = QStringLiteral("工号 %1 已存在").arg(person->empNo);
        }
        return false;
    }

    const QString salt = PasswordUtil::generateSalt();
    const QString hash = PasswordUtil::hashPassword(password, salt);
    const QString createdAt = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));

    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral(
        "INSERT INTO person (emp_no, name, dept, role, pwd_salt, pwd_hash, photo_path, status, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    query.addBindValue(person->empNo);
    query.addBindValue(person->name);
    query.addBindValue(person->dept);
    query.addBindValue(person->role);
    query.addBindValue(salt);
    query.addBindValue(hash);
    query.addBindValue(person->photoPath);
    query.addBindValue(person->status);
    query.addBindValue(createdAt);

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("写入人员失败：%1").arg(query.lastError().text());
        }
        return false;
    }

    person->id = query.lastInsertId().toInt();
    person->salt = salt;
    person->hash = hash;
    person->createdAt = createdAt;
    return true;
}

bool PersonDao::update(Person *person, const QString &newPassword, QString *error)
{
    if (!person || person->id <= 0) {
        return false;
    }
    if (empNoExists(person->empNo, person->id)) {
        if (error) {
            *error = QStringLiteral("工号 %1 已被其他人员使用").arg(person->empNo);
        }
        return false;
    }

    QSqlQuery query(Database::instance().db());
    if (newPassword.isEmpty()) {
        query.prepare(QStringLiteral(
            "UPDATE person SET emp_no = ?, name = ?, dept = ?, role = ?, photo_path = ? WHERE id = ?"));
        query.addBindValue(person->empNo);
        query.addBindValue(person->name);
        query.addBindValue(person->dept);
        query.addBindValue(person->role);
        query.addBindValue(person->photoPath);
        query.addBindValue(person->id);
    } else {
        const QString salt = PasswordUtil::generateSalt();
        const QString hash = PasswordUtil::hashPassword(newPassword, salt);
        query.prepare(QStringLiteral(
            "UPDATE person SET emp_no = ?, name = ?, dept = ?, role = ?, photo_path = ?, pwd_salt = ?, pwd_hash = ? "
            "WHERE id = ?"));
        query.addBindValue(person->empNo);
        query.addBindValue(person->name);
        query.addBindValue(person->dept);
        query.addBindValue(person->role);
        query.addBindValue(person->photoPath);
        query.addBindValue(salt);
        query.addBindValue(hash);
        query.addBindValue(person->id);
    }

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("更新人员失败：%1").arg(query.lastError().text());
        }
        return false;
    }
    return true;
}

bool PersonDao::setStatus(int id, int status, QString *error)
{
    QSqlQuery query(Database::instance().db());
    query.prepare(QStringLiteral("UPDATE person SET status = ? WHERE id = ?"));
    query.addBindValue(status);
    query.addBindValue(id);
    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("更新状态失败：%1").arg(query.lastError().text());
        }
        return false;
    }
    return true;
}

bool PersonDao::verify(const QString &empNo, const QString &password, Person *out, QString *reason)
{
    Person person;
    if (!findByEmpNo(empNo.trimmed(), &person)) {
        if (reason) {
            *reason = QStringLiteral("工号不存在");
        }
        return false;
    }
    if (person.status != 1) {
        if (reason) {
            *reason = QStringLiteral("该人员已停用");
        }
        return false;
    }
    if (!PasswordUtil::verify(password, person.salt, person.hash)) {
        if (reason) {
            *reason = QStringLiteral("密码错误");
        }
        return false;
    }
    if (out) {
        *out = person;
    }
    return true;
}
