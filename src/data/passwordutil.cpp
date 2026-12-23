#include "passwordutil.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QRandomGenerator>

QString PasswordUtil::generateSalt(int byteCount)
{
    if (byteCount <= 0) {
        return QString();
    }
    QByteArray salt;
    salt.resize(byteCount);
    for (int i = 0; i < byteCount; ++i) {
        salt[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    }
    return QString::fromLatin1(salt.toHex());
}

QString PasswordUtil::hashPassword(const QString &password, const QString &salt)
{
    const QByteArray raw = salt.toUtf8() + QByteArray(":") + password.toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(raw, QCryptographicHash::Sha256).toHex());
}

bool PasswordUtil::verify(const QString &password, const QString &salt, const QString &expectedHash)
{
    const QString actual = hashPassword(password, salt);
    // 逐字符比较，避免提前返回带来的时序差异
    if (actual.size() != expectedHash.size()) {
        return false;
    }
    char diff = 0;
    for (int i = 0; i < actual.size(); ++i) {
        diff |= static_cast<char>(actual.at(i).unicode() ^ expectedHash.at(i).unicode());
    }
    return diff == 0;
}
