#ifndef RECORDSERVICE_H
#define RECORDSERVICE_H

#include "data/dao/passrecorddao.h"

#include <QString>
#include <QVector>

/**
 * 通行记录导出服务。
 */
class RecordService
{
public:
    // 导出为 UTF-8（带 BOM）CSV，便于 Excel 直接打开
    static bool exportCsv(const QString &filePath, const QVector<PassRecord> &records, QString *error = nullptr);
};

#endif // RECORDSERVICE_H
