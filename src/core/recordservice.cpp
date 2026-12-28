#include "recordservice.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QStringList>

namespace {

QString csvField(QString text)
{
    if (text.contains(QLatin1Char(',')) || text.contains(QLatin1Char('"'))
        || text.contains(QLatin1Char('\n')) || text.contains(QLatin1Char('\r'))) {
        text.replace(QStringLiteral("\""), QStringLiteral("\"\""));
        return QStringLiteral("\"") + text + QStringLiteral("\"");
    }
    return text;
}

QString directionText(const QString &direction)
{
    if (direction == QLatin1String("in")) {
        return QStringLiteral("进入");
    }
    if (direction == QLatin1String("out")) {
        return QStringLiteral("离开");
    }
    return direction;
}

} // namespace

bool RecordService::exportCsv(const QString &filePath, const QVector<PassRecord> &records, QString *error)
{
    QFileInfo info(filePath);
    if (!info.absoluteDir().exists() && !QDir().mkpath(info.absolutePath())) {
        if (error) {
            *error = QStringLiteral("无法创建导出目录：%1").arg(info.absolutePath());
        }
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) {
            *error = QStringLiteral("无法写入文件：%1（%2）").arg(filePath, file.errorString());
        }
        return false;
    }

    // UTF-8 BOM，保证 Excel 正确识别中文
    file.write("\xEF\xBB\xBF");

    QStringList lines;
    lines << QStringLiteral("序号,通行时间,类型,姓名,工号,方向,结果,原因,设备编号,抓拍路径");

    int index = 1;
    for (const PassRecord &r : records) {
        QStringList fields;
        fields << QString::number(index++)
               << r.ts
               << (r.subjectType == QLatin1String("person") ? QStringLiteral("员工") : QStringLiteral("访客"))
               << r.subjectName
               << r.subjectCode
               << directionText(r.direction)
               << (r.result == QLatin1String("allow") ? QStringLiteral("放行") : QStringLiteral("拒绝"))
               << r.reason
               << QStringLiteral("1号门禁(#%1)").arg(r.deviceId)
               << r.snapshotPath;

        QStringList escaped;
        for (const QString &field : fields) {
            escaped << csvField(field);
        }
        lines << escaped.join(QLatin1Char(','));
    }

    const QByteArray data = (lines.join(QStringLiteral("\r\n")) + QStringLiteral("\r\n")).toUtf8();
    if (file.write(data) != data.size()) {
        if (error) {
            *error = QStringLiteral("写入文件不完整：%1").arg(file.errorString());
        }
        return false;
    }
    file.close();
    return true;
}
