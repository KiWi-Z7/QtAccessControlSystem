#include "passrecordtablemodel.h"

#include <QColor>
#include <QFileInfo>

PassRecordTableModel::PassRecordTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int PassRecordTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_records.size();
}

int PassRecordTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant PassRecordTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_records.size()) {
        return QVariant();
    }
    const PassRecord &r = m_records.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColTs: return r.ts.left(19);
        case ColType: return r.subjectType == QLatin1String("person") ? QStringLiteral("员工") : QStringLiteral("访客");
        case ColName: {
            if (!r.subjectName.isEmpty()) {
                return r.subjectName;
            }
            return r.subjectType == QLatin1String("person") ? QStringLiteral("（已删除人员）") : QStringLiteral("（未知访客）");
        }
        case ColCode: return r.subjectCode.isEmpty() ? QStringLiteral("—") : r.subjectCode;
        case ColResult: return r.result == QLatin1String("allow") ? QStringLiteral("放行") : QStringLiteral("拒绝");
        case ColReason: return r.reason;
        case ColSnapshot: return r.snapshotPath.isEmpty() ? QStringLiteral("无") : QFileInfo(r.snapshotPath).fileName();
        default: break;
        }
    } else if (role == Qt::TextAlignmentRole) {
        if (index.column() == ColType || index.column() == ColResult || index.column() == ColCode) {
            return static_cast<int>(Qt::AlignCenter);
        }
    } else if (role == Qt::ForegroundRole) {
        if (index.column() == ColResult) {
            return r.result == QLatin1String("allow") ? QColor(0x4c, 0xaf, 0x50) : QColor(0xe0, 0x6c, 0x6c);
        }
        if (index.column() == ColSnapshot && r.snapshotPath.isEmpty()) {
            return QColor(0x8b, 0x95, 0xa3);
        }
    } else if (role == Qt::ToolTipRole && index.column() == ColSnapshot) {
        return r.snapshotPath;
    } else if (role == Qt::UserRole) {
        return r.id;
    }
    return QVariant();
}

QVariant PassRecordTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }
    switch (section) {
    case ColTs: return QStringLiteral("通行时间");
    case ColType: return QStringLiteral("类型");
    case ColName: return QStringLiteral("姓名");
    case ColCode: return QStringLiteral("工号");
    case ColResult: return QStringLiteral("结果");
    case ColReason: return QStringLiteral("原因");
    case ColSnapshot: return QStringLiteral("抓拍留证");
    default: return QVariant();
    }
}

void PassRecordTableModel::reload(const PassRecordFilter &filter)
{
    beginResetModel();
    m_records = PassRecordDao::list(filter);
    endResetModel();
}

const PassRecord &PassRecordTableModel::recordAt(int row) const
{
    return m_records.at(row);
}

const QVector<PassRecord> &PassRecordTableModel::records() const
{
    return m_records;
}

int PassRecordTableModel::recordCount() const
{
    return m_records.size();
}
