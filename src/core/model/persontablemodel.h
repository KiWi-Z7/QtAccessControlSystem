#ifndef PERSONTABLEMODEL_H
#define PERSONTABLEMODEL_H

#include "data/dao/persondao.h"

#include <QAbstractTableModel>
#include <QVector>

/**
 * 人员表格模型：以 PersonDao 为数据源，供 QTableView 展示。
 */
class PersonTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        ColEmpNo = 0,
        ColName,
        ColDept,
        ColRole,
        ColStatus,
        ColCreatedAt,
        ColumnCount
    };

    explicit PersonTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    // 重新从数据库加载，keyword 为空加载全部
    void reload(const QString &keyword = QString());
    const Person &personAt(int row) const;
    int personCount() const;

private:
    QVector<Person> m_persons;
};

#endif // PERSONTABLEMODEL_H
