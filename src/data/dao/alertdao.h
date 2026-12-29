#ifndef ALERTDAO_H
#define ALERTDAO_H

#include <QString>
#include <QVector>

struct Alert
{
    int id = 0;
    QString level;     // info / warning / error
    QString type;      // device_offline / heartbeat_timeout / command_failed / invalid_frame / door_error ...
    QString message;
    QString ts;
    bool acked = false;

    static QString levelText(const QString &level);
};

/**
 * 告警表 DAO：写入通信与设备异常告警，查询最近告警并支持确认。
 */
class AlertDao
{
public:
    static bool add(const QString &level, const QString &type, const QString &message, Alert *out = nullptr);
    static QVector<Alert> list(int limit = 20);
    static bool acknowledge(int id);
    static int acknowledgeAll();
    static int unackedCount();
};

#endif // ALERTDAO_H
