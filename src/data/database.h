#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

/**
 * SQLite 数据库管理：负责打开数据库、建表与初始种子数据。
 * 全工程共用一条名为 "access_main" 的连接。
 */
class Database
{
public:
    static Database &instance();

    // dbPath 为空时使用可执行文件同级目录下的 data/access.db
    bool open(const QString &dbPath = QString());
    void close();

    bool isOpen() const;
    QSqlDatabase db() const;
    QString databasePath() const;
    QString lastError() const;

    static QString defaultDatabasePath();

private:
    Database() = default;
    ~Database();
    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    bool createTables(QSqlDatabase &db);
    bool seedData(QSqlDatabase &db);

    QString m_dbPath;
    QString m_lastError;
};

#endif // DATABASE_H
