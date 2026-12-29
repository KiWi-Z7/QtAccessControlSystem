#ifndef DEVICEDAO_H
#define DEVICEDAO_H

#include <QString>

/**
 * 门禁设备表 DAO：持久化设备在线状态与最近在线时间。
 */
class DeviceDao
{
public:
    // 更新设备在线状态；上线时同步刷新 last_seen
    static bool setOnline(int deviceId, bool online);

    // 读取设备最近在线时间（未上线过返回空字符串）
    static QString lastSeen(int deviceId);
};

#endif // DEVICEDAO_H
