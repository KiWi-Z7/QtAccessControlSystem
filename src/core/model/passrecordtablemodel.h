#ifndef PASSRECORDTABLEMODEL_H
#define PASSRECORDTABLEMODEL_H

#include "data/dao/passrecorddao.h"

#include <QAbstractTableModel>
#include <QVector>

/**
 * 通行记录表格模型。
 */
class PassRecordTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        ColTs = 0,
        ColType,
        ColName,
        ColCode,
        ColResult,
        ColReason,
        ColSnapshot,
        ColumnCount
    };

    explicit PassRecordTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    void reload(const PassRecordFilter &filter = PassRecordFilter());
    const PassRecord &recordAt(int row) const;
    const QVector<PassRecord> &records() const;
    int recordCount() const;

private:
    QVector<PassRecord> m_records;
};

#endif // PASSRECORDTABLEMODEL_H
