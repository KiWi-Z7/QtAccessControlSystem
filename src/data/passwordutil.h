#ifndef PASSWORDUTIL_H
#define PASSWORDUTIL_H

#include <QString>

/**
 * 密码工具：随机 salt + SHA-256 摘要，数据库中不保存明文密码。
 * 存储格式：pwd_salt = 十六进制随机串，pwd_hash = SHA-256(salt + ":" + password)。
 */
class PasswordUtil
{
public:
    static QString generateSalt(int byteCount = 16);
    static QString hashPassword(const QString &password, const QString &salt);
    static bool verify(const QString &password, const QString &salt, const QString &expectedHash);
};

#endif // PASSWORDUTIL_H
