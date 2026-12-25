#include "persontablemodel.h"

#include <QColor>

PersonTableModel::PersonTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{
}

int PersonTableModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_persons.size();
}

int PersonTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant PersonTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_persons.size()) {
        return QVariant();
    }
    const Person &p = m_persons.at(index.row());

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColEmpNo: return p.empNo;
        case ColName: return p.name;
        case ColDept: return p.dept;
        case ColRole: return p.role;
        case ColStatus: return p.status == 1 ? QStringLiteral("启用") : QStringLiteral("停用");
        case ColCreatedAt: return p.createdAt;
        default: break;
        }
    } else if (role == Qt::TextAlignmentRole) {
        if (index.column() == ColStatus || index.column() == ColCreatedAt) {
            return static_cast<int>(Qt::AlignCenter);
        }
    } else if (role == Qt::ForegroundRole && index.column() == ColStatus) {
        return p.status == 1 ? QColor(0x4c, 0xaf, 0x50) : QColor(0xe0, 0x6c, 0x6c);
    } else if (role == Qt::UserRole) {
        return p.id;
    }
    return QVariant();
}

QVariant PersonTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }
    switch (section) {
    case ColEmpNo: return QStringLiteral("工号");
    case ColName: return QStringLiteral("姓名");
    case ColDept: return QStringLiteral("部门");
    case ColRole: return QStringLiteral("角色");
    case ColStatus: return QStringLiteral("状态");
    case ColCreatedAt: return QStringLiteral("登记时间");
    default: return QVariant();
    }
}

void PersonTableModel::reload(const QString &keyword)
{
    beginResetModel();
    m_persons = PersonDao::list(keyword);
    endResetModel();
}

const Person &PersonTableModel::personAt(int row) const
{
    return m_persons.at(row);
}

int PersonTableModel::personCount() const
{
    return m_persons.size();
}
