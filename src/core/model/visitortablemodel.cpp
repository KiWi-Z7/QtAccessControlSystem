#include "visitortablemodel.h"

#include <QColor>

VisitorTableModel::VisitorTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int VisitorTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_visitors.size();
}

int VisitorTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant VisitorTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visitors.size()) {
        return QVariant();
    }
    const Visitor &v = m_visitors.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColName: return v.name;
        case ColPhone: return v.phone;
        case ColHost: return v.host;
        case ColValidFrom: return v.validFrom.left(16);
        case ColValidTo: return v.validTo.left(16);
        case ColStatus: return Visitor::statusText(v.status);
        case ColPassCode: return v.passCode.isEmpty() ? QStringLiteral("—") : v.passCode;
        case ColCreatedAt: return v.createdAt.left(16);
        default: break;
        }
    } else if (role == Qt::TextAlignmentRole) {
        if (index.column() == ColStatus || index.column() == ColPassCode
            || index.column() == ColValidFrom || index.column() == ColValidTo) {
            return static_cast<int>(Qt::AlignCenter);
        }
    } else if (role == Qt::ForegroundRole) {
        if (index.column() == ColStatus) {
            switch (v.status) {
            case 0: return QColor(0xe6, 0xc1, 0x5a);   // 待审核
            case 1: return QColor(0x4c, 0xaf, 0x50);   // 已通过
            case 2: return QColor(0xe0, 0x6c, 0x6c);   // 已拒绝
            case 3: return QColor(0x8b, 0x95, 0xa3);   // 已过期
            default: break;
            }
        } else if (index.column() == ColPassCode && !v.passCode.isEmpty()) {
            return QColor(0x6d, 0xb8, 0xff);
        }
    } else if (role == Qt::UserRole) {
        return v.id;
    }
    return QVariant();
}

QVariant VisitorTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }
    switch (section) {
    case ColName: return QStringLiteral("访客姓名");
    case ColPhone: return QStringLiteral("手机号");
    case ColHost: return QStringLiteral("被访人");
    case ColValidFrom: return QStringLiteral("生效时间");
    case ColValidTo: return QStringLiteral("失效时间");
    case ColStatus: return QStringLiteral("状态");
    case ColPassCode: return QStringLiteral("临时授权码");
    case ColCreatedAt: return QStringLiteral("登记时间");
    default: return QVariant();
    }
}

void VisitorTableModel::reload(const QString &keyword)
{
    beginResetModel();
    m_visitors = VisitorDao::list(keyword);
    endResetModel();
}

const Visitor &VisitorTableModel::visitorAt(int row) const
{
    return m_visitors.at(row);
}

int VisitorTableModel::visitorCount() const
{
    return m_visitors.size();
}
