#include "recordpage.h"

#include "core/model/passrecordtablemodel.h"
#include "core/recordservice.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QTableView>
#include <QTime>
#include <QVariant>
#include <QVBoxLayout>

RecordPage::RecordPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    onReset();
}

void RecordPage::setupUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    // 标题行
    QHBoxLayout *titleRow = new QHBoxLayout;
    QLabel *title = new QLabel(QStringLiteral("通行记录"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    m_countLabel = new QLabel(this);
    m_countLabel->setObjectName(QStringLiteral("countLabel"));
    titleRow->addWidget(title);
    titleRow->addStretch();
    titleRow->addWidget(m_countLabel);
    layout->addLayout(titleRow);

    layout->addWidget(createFilterBar());

    // 内容区：左侧表格 + 右侧抓拍详情
    QHBoxLayout *contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(14);

    m_model = new PassRecordTableModel(this);
    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(PassRecordTableModel::ColTs, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(PassRecordTableModel::ColType, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(PassRecordTableModel::ColResult, QHeaderView::ResizeToContents);
    connect(m_table->selectionModel(), &QItemSelectionModel::currentRowChanged,
            this, &RecordPage::onSelectionChanged);
    contentLayout->addWidget(m_table, 1);
    contentLayout->addWidget(createDetailPanel());

    layout->addLayout(contentLayout, 1);
}

QWidget *RecordPage::createFilterBar()
{
    QWidget *container = new QWidget(this);
    QVBoxLayout *bar = new QVBoxLayout(container);
    bar->setContentsMargins(0, 0, 0, 0);
    bar->setSpacing(10);

    // 第一行：时间筛选 + 导出
    QHBoxLayout *row1 = new QHBoxLayout;
    row1->setSpacing(10);

    m_timeFilterCheck = new QCheckBox(QStringLiteral("按时间筛选"), container);
    m_timeFilterCheck->setChecked(true);
    row1->addWidget(m_timeFilterCheck);

    m_fromEdit = new QDateTimeEdit(container);
    m_fromEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    m_fromEdit->setCalendarPopup(true);
    row1->addWidget(m_fromEdit);

    row1->addWidget(new QLabel(QStringLiteral("至"), container));

    m_toEdit = new QDateTimeEdit(container);
    m_toEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd HH:mm"));
    m_toEdit->setCalendarPopup(true);
    row1->addWidget(m_toEdit);

    row1->addStretch();

    QPushButton *exportBtn = new QPushButton(QStringLiteral("导出 CSV"), container);
    connect(exportBtn, &QPushButton::clicked, this, &RecordPage::onExportCsv);
    row1->addWidget(exportBtn);
    bar->addLayout(row1);

    // 第二行：类型 / 结果 / 关键字 / 查询 / 重置
    QHBoxLayout *row2 = new QHBoxLayout;
    row2->setSpacing(10);

    m_typeCombo = new QComboBox(container);
    m_typeCombo->addItems({QStringLiteral("全部类型"), QStringLiteral("员工"), QStringLiteral("访客")});
    row2->addWidget(m_typeCombo);

    m_resultCombo = new QComboBox(container);
    m_resultCombo->addItems({QStringLiteral("全部结果"), QStringLiteral("放行"), QStringLiteral("拒绝")});
    row2->addWidget(m_resultCombo);

    m_keywordEdit = new QLineEdit(container);
    m_keywordEdit->setObjectName(QStringLiteral("searchEdit"));
    m_keywordEdit->setPlaceholderText(QStringLiteral("按姓名 / 工号 / 原因搜索"));
    m_keywordEdit->setClearButtonEnabled(true);
    connect(m_keywordEdit, &QLineEdit::returnPressed, this, &RecordPage::onQuery);
    row2->addWidget(m_keywordEdit, 1);

    QPushButton *queryBtn = new QPushButton(QStringLiteral("查询"), container);
    queryBtn->setProperty("accent", true);
    connect(queryBtn, &QPushButton::clicked, this, &RecordPage::onQuery);
    row2->addWidget(queryBtn);

    QPushButton *resetBtn = new QPushButton(QStringLiteral("重置"), container);
    connect(resetBtn, &QPushButton::clicked, this, &RecordPage::onReset);
    row2->addWidget(resetBtn);

    bar->addLayout(row2);
    return container;
}

QWidget *RecordPage::createDetailPanel()
{
    QFrame *panel = new QFrame(this);
    panel->setObjectName(QStringLiteral("card"));
    panel->setFixedWidth(248);

    QVBoxLayout *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QLabel *panelTitle = new QLabel(QStringLiteral("抓拍留证"), panel);
    panelTitle->setObjectName(QStringLiteral("cardTitle"));
    panelLayout->addWidget(panelTitle);

    m_previewLabel = new QLabel(panel);
    m_previewLabel->setObjectName(QStringLiteral("snapshotPreview"));
    m_previewLabel->setFixedSize(214, 160);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setText(QStringLiteral("选择记录查看留证"));
    panelLayout->addWidget(m_previewLabel);

    m_detailLabel = new QLabel(panel);
    m_detailLabel->setObjectName(QStringLiteral("recordDetail"));
    m_detailLabel->setWordWrap(true);
    m_detailLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    panelLayout->addWidget(m_detailLabel);

    panelLayout->addStretch();
    return panel;
}

PassRecordFilter RecordPage::buildFilter() const
{
    PassRecordFilter filter;
    if (m_timeFilterCheck->isChecked()) {
        filter.dateFrom = m_fromEdit->dateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        filter.dateTo = m_toEdit->dateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    }
    switch (m_typeCombo->currentIndex()) {
    case 1: filter.subjectType = QStringLiteral("person"); break;
    case 2: filter.subjectType = QStringLiteral("visitor"); break;
    default: break;
    }
    switch (m_resultCombo->currentIndex()) {
    case 1: filter.result = QStringLiteral("allow"); break;
    case 2: filter.result = QStringLiteral("deny"); break;
    default: break;
    }
    filter.keyword = m_keywordEdit->text();
    return filter;
}

void RecordPage::refresh()
{
    onQuery();
}

void RecordPage::onQuery()
{
    m_model->reload(buildFilter());
    m_countLabel->setText(QStringLiteral("共 %1 条").arg(m_model->recordCount()));
    clearDetail();
}

void RecordPage::onReset()
{
    const QDate today = QDate::currentDate();
    m_timeFilterCheck->setChecked(true);
    m_fromEdit->setDateTime(QDateTime(today, QTime(0, 0, 0)));
    m_toEdit->setDateTime(QDateTime(today, QTime(23, 59, 59)));
    m_typeCombo->setCurrentIndex(0);
    m_resultCombo->setCurrentIndex(0);
    m_keywordEdit->clear();
    onQuery();
}

void RecordPage::onSelectionChanged()
{
    const QModelIndex current = m_table->currentIndex();
    updateDetail(current);
}

void RecordPage::updateDetail(const QModelIndex &current)
{
    if (!current.isValid() || current.row() < 0 || current.row() >= m_model->recordCount()) {
        clearDetail();
        return;
    }
    const PassRecord &r = m_model->recordAt(current.row());

    if (r.snapshotPath.isEmpty() || !QFileInfo::exists(r.snapshotPath)) {
        m_previewLabel->setPixmap(QPixmap());
        m_previewLabel->setText(r.snapshotPath.isEmpty() ? QStringLiteral("无抓拍留证")
                                                         : QStringLiteral("留证文件不存在"));
    } else {
        QPixmap pixmap(r.snapshotPath);
        if (pixmap.isNull()) {
            m_previewLabel->setPixmap(QPixmap());
            m_previewLabel->setText(QStringLiteral("图片无法加载"));
        } else {
            m_previewLabel->setText(QString());
            m_previewLabel->setPixmap(pixmap.scaled(m_previewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }

    const QString typeText = r.subjectType == QLatin1String("person") ? QStringLiteral("员工") : QStringLiteral("访客");
    QString subjectLine = r.subjectName.isEmpty() ? QStringLiteral("—") : r.subjectName;
    if (!r.subjectCode.isEmpty()) {
        subjectLine += QStringLiteral("（%1）").arg(r.subjectCode);
    }
    const QString resultText = r.result == QLatin1String("allow") ? QStringLiteral("放行") : QStringLiteral("拒绝");
    const QString snapshotName = r.snapshotPath.isEmpty() ? QStringLiteral("无") : QFileInfo(r.snapshotPath).fileName();

    m_detailLabel->setText(QStringLiteral(
        "姓名：%1\n"
        "类型：%2\n"
        "时间：%3\n"
        "结果：%4\n"
        "原因：%5\n"
        "设备：1号门禁（#%6）\n"
        "留证：%7")
                               .arg(subjectLine,
                                    typeText,
                                    r.ts.left(19),
                                    resultText,
                                    r.reason,
                                    QString::number(r.deviceId),
                                    snapshotName));
}

void RecordPage::clearDetail()
{
    m_previewLabel->setPixmap(QPixmap());
    m_previewLabel->setText(QStringLiteral("选择记录查看留证"));
    m_detailLabel->clear();
}

void RecordPage::onExportCsv()
{
    if (m_model->recordCount() <= 0) {
        QMessageBox::information(this, QStringLiteral("导出 CSV"), QStringLiteral("当前筛选条件下没有可导出的记录。"));
        return;
    }

    const QString defaultDir = QCoreApplication::applicationDirPath() + QStringLiteral("/data/exports");
    QDir().mkpath(defaultDir);
    const QString defaultName = QStringLiteral("通行记录_%1.csv")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));

    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("导出通行记录"),
        defaultDir + QStringLiteral("/") + defaultName,
        QStringLiteral("CSV 文件 (*.csv)"));
    if (path.isEmpty()) {
        return;
    }

    QString error;
    if (!RecordService::exportCsv(path, m_model->records(), &error)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"), error);
        return;
    }
    QMessageBox::information(
        this,
        QStringLiteral("导出成功"),
        QStringLiteral("已导出 %1 条记录到：\n%2").arg(m_model->recordCount()).arg(path));
}
