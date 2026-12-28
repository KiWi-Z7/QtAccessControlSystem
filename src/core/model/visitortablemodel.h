#ifndef VISITORTABLEMODEL_H
#define VISITORTABLEMODEL_H

#include "data/dao/visitordao.h"

#include <QAbstractTableModel>
#include <QVector>

/**
 * 访客表格模型：展示访客预约、状态与临时授权码。
 */
class VisitorTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        ColName = 0,
        ColPhone,
        ColHost,
        ColValidFrom,
        ColValidTo,
        ColStatus,
        ColPassCode,
        ColCreatedAt,
        ColumnCount
    };

    explicit VisitorTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    void reload(const QString &keyword = QString());
    const Visitor &visitorAt(int row) const;
    int visitorCount() const;

private:
    QVector<Visitor> m_visitors;
};

#endif // VISITORTABLEMODEL_H
