#include "database.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char *kConnectionName = "access_main";
}

Database &Database::instance()
{
    static Database db;
    return db;
}

Database::~Database()
{
    close();
}

QString Database::defaultDatabasePath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/data/access.db");
}

bool Database::open(const QString &dbPath)
{
    const QString targetPath = dbPath.isEmpty() ? defaultDatabasePath() : dbPath;

    // 已打开且路径未变，直接复用
    if (QSqlDatabase::contains(QLatin1String(kConnectionName))) {
        QSqlDatabase existing = QSqlDatabase::database(QLatin1String(kConnectionName));
        if (existing.isOpen() && m_dbPath == targetPath) {
            return true;
        }
        close();
    }

    // 确保数据目录存在
    QFileInfo info(targetPath);
    QDir dir = info.absoluteDir();
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        m_lastError = QStringLiteral("无法创建数据目录：%1").arg(dir.absolutePath());
        return false;
    }

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QLatin1String(kConnectionName));
    db.setDatabaseName(targetPath);
    if (!db.open()) {
        m_lastError = QStringLiteral("打开数据库失败：%1").arg(db.lastError().text());
        QSqlDatabase::removeDatabase(QLatin1String(kConnectionName));
        return false;
    }

    m_dbPath = targetPath;

    if (!createTables(db) || !seedData(db)) {
        close();
        return false;
    }
    return true;
}

void Database::close()
{
    if (!QSqlDatabase::contains(QLatin1String(kConnectionName))) {
        return;
    }
    {
        QSqlDatabase db = QSqlDatabase::database(QLatin1String(kConnectionName), false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(QLatin1String(kConnectionName));
    m_dbPath.clear();
}

bool Database::isOpen() const
{
    if (!QSqlDatabase::contains(QLatin1String(kConnectionName))) {
        return false;
    }
    return QSqlDatabase::database(QLatin1String(kConnectionName), false).isOpen();
}

QSqlDatabase Database::db() const
{
    return QSqlDatabase::database(QLatin1String(kConnectionName));
}

QString Database::databasePath() const
{
    return m_dbPath;
}

QString Database::lastError() const
{
    return m_lastError;
}

bool Database::createTables(QSqlDatabase &db)
{
    const QStringList statements = {
        // 人员表：员工工号 + 密码哈希
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS person ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  emp_no TEXT NOT NULL UNIQUE,"
            "  name TEXT NOT NULL,"
            "  dept TEXT DEFAULT '',"
            "  role TEXT DEFAULT '员工',"
            "  pwd_salt TEXT NOT NULL,"
            "  pwd_hash TEXT NOT NULL,"
            "  photo_path TEXT DEFAULT '',"
            "  status INTEGER NOT NULL DEFAULT 1,"
            "  created_at TEXT NOT NULL"
            ")"),
        // 访客表：预约时段 + 临时授权码
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS visitor ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  name TEXT NOT NULL,"
            "  phone TEXT DEFAULT '',"
            "  host TEXT DEFAULT '',"
            "  valid_from TEXT NOT NULL,"
            "  valid_to TEXT NOT NULL,"
            "  status INTEGER NOT NULL DEFAULT 0,"   // 0 待审核 1 已通过 2 已拒绝 3 已过期
            "  pass_code TEXT DEFAULT '',"
            "  created_at TEXT NOT NULL"
            ")"),
        // 通行记录表
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS pass_record ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  subject_type TEXT NOT NULL,"              // person / visitor
            "  subject_id INTEGER NOT NULL,"
            "  direction TEXT NOT NULL DEFAULT 'in',"    // in / out
            "  result TEXT NOT NULL,"                    // allow / deny
            "  reason TEXT DEFAULT '',"
            "  snapshot_path TEXT DEFAULT '',"
            "  device_id INTEGER NOT NULL DEFAULT 1,"
            "  ts TEXT NOT NULL"
            ")"),
        // 门禁设备表
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS device ("
            "  id INTEGER PRIMARY KEY,"
            "  name TEXT NOT NULL,"
            "  host TEXT NOT NULL,"
            "  port INTEGER NOT NULL,"
            "  online INTEGER NOT NULL DEFAULT 0,"
            "  last_seen TEXT DEFAULT ''"
            ")"),
        // 告警表
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS alert ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  level TEXT NOT NULL DEFAULT 'info',"      // info / warning / error
            "  type TEXT NOT NULL,"
            "  message TEXT NOT NULL,"
            "  ts TEXT NOT NULL,"
            "  acked INTEGER NOT NULL DEFAULT 0"
            ")"),
        // 常用查询索引
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_pass_record_ts ON pass_record(ts)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_pass_record_subject ON pass_record(subject_type, subject_id)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_visitor_pass_code ON visitor(pass_code)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_alert_ts ON alert(ts)")
    };

    QSqlQuery query(db);
    for (const QString &sql : statements) {
        if (!query.exec(sql)) {
            m_lastError = QStringLiteral("建表失败：%1").arg(query.lastError().text());
            return false;
        }
    }
    return true;
}

bool Database::seedData(QSqlDatabase &db)
{
    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT COUNT(*) FROM device"))) {
        m_lastError = QStringLiteral("读取设备表失败：%1").arg(query.lastError().text());
        return false;
    }
    int count = 0;
    if (query.next()) {
        count = query.value(0).toInt();
    }
    if (count > 0) {
        return true;
    }

    // 预置 1 号门禁设备（对应内置虚拟门锁，监听 127.0.0.1:9100）
    if (!query.exec(QStringLiteral(
            "INSERT INTO device (id, name, host, port, online, last_seen) "
            "VALUES (1, '1号门禁', '127.0.0.1', 9100, 0, '')"))) {
        m_lastError = QStringLiteral("初始化设备数据失败：%1").arg(query.lastError().text());
        return false;
    }
    return true;
}
