#ifndef RECORDPAGE_H
#define RECORDPAGE_H

#include "data/dao/passrecorddao.h"

#include <QWidget>

class PassRecordTableModel;
class QTableView;
class QDateTimeEdit;
class QCheckBox;
class QComboBox;
class QLineEdit;
class QLabel;

/**
 * 通行记录页：按时间 / 类型 / 结果 / 关键字筛选，查看抓拍留证，导出 CSV。
 */
class RecordPage : public QWidget
{
    Q_OBJECT

public:
    explicit RecordPage(QWidget *parent = nullptr);

public slots:
    // 按当前筛选条件重新查询
    void refresh();

private slots:
    void onQuery();
    void onReset();
    void onExportCsv();
    void onSelectionChanged();

private:
    void setupUi();
    QWidget *createFilterBar();
    QWidget *createDetailPanel();
    PassRecordFilter buildFilter() const;
    void updateDetail(const QModelIndex &current);
    void clearDetail();

    PassRecordTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QCheckBox *m_timeFilterCheck = nullptr;
    QDateTimeEdit *m_fromEdit = nullptr;
    QDateTimeEdit *m_toEdit = nullptr;
    QComboBox *m_typeCombo = nullptr;
    QComboBox *m_resultCombo = nullptr;
    QLineEdit *m_keywordEdit = nullptr;
    QLabel *m_countLabel = nullptr;
    QLabel *m_previewLabel = nullptr;
    QLabel *m_detailLabel = nullptr;
};

#endif // RECORDPAGE_H
