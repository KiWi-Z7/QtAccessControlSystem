#include "visitorpage.h"

#include "core/model/visitortablemodel.h"
#include "data/dao/visitordao.h"
#include "ui/dialogs/visitordialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QTimer>
#include <QVBoxLayout>

VisitorPage::VisitorPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refresh();

    // 定时检查授权是否过期（每 5 秒）
    m_expireTimer = new QTimer(this);
    m_expireTimer->setInterval(5000);
    connect(m_expireTimer, &QTimer::timeout, this, &VisitorPage::onExpireTick);
    m_expireTimer->start();
}

void VisitorPage::setupUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // 标题行
    QHBoxLayout *titleRow = new QHBoxLayout;
    QLabel *title = new QLabel(QStringLiteral("访客预约"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    m_countLabel = new QLabel(this);
    m_countLabel->setObjectName(QStringLiteral("countLabel"));
    titleRow->addWidget(title);
    titleRow->addStretch();
    titleRow->addWidget(m_countLabel);
    layout->addLayout(titleRow);

    // 工具栏
    QHBoxLayout *toolbar = new QHBoxLayout;
    toolbar->setSpacing(10);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setObjectName(QStringLiteral("searchEdit"));
    m_searchEdit->setPlaceholderText(QStringLiteral("按姓名 / 手机号 / 被访人 / 授权码搜索"));
    m_searchEdit->setClearButtonEnabled(true);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &VisitorPage::onSearchChanged);
    toolbar->addWidget(m_searchEdit);
    toolbar->addStretch();

    QPushButton *addBtn = new QPushButton(QStringLiteral("新增预约"), this);
    addBtn->setProperty("accent", true);
    connect(addBtn, &QPushButton::clicked, this, &VisitorPage::onAdd);

    m_approveBtn = new QPushButton(QStringLiteral("审核通过"), this);
    connect(m_approveBtn, &QPushButton::clicked, this, &VisitorPage::onApprove);

    m_rejectBtn = new QPushButton(QStringLiteral("拒绝"), this);
    connect(m_rejectBtn, &QPushButton::clicked, this, &VisitorPage::onReject);

    QPushButton *refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
    connect(refreshBtn, &QPushButton::clicked, this, &VisitorPage::refresh);

    toolbar->addWidget(addBtn);
    toolbar->addWidget(m_approveBtn);
    toolbar->addWidget(m_rejectBtn);
    toolbar->addWidget(refreshBtn);
    layout->addLayout(toolbar);

    // 表格
    m_model = new VisitorTableModel(this);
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
    m_table->horizontalHeader()->setSectionResizeMode(VisitorTableModel::ColStatus, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(VisitorTableModel::ColPassCode, QHeaderView::ResizeToContents);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &VisitorPage::updateActionState);
    connect(m_table, &QTableView::doubleClicked, this, &VisitorPage::onApprove);
    layout->addWidget(m_table, 1);

    updateActionState();
}

void VisitorPage::refresh()
{
    m_model->reload(m_searchEdit->text());
    m_countLabel->setText(QStringLiteral("共 %1 条").arg(m_model->visitorCount()));
    updateActionState();
}

void VisitorPage::onAdd()
{
    VisitorDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    Visitor visitor = dialog.visitor();
    QString error;
    if (!VisitorDao::insert(&visitor, &error)) {
        QMessageBox::warning(this, QStringLiteral("登记失败"), error);
        return;
    }

    refresh();
    selectVisitorById(visitor.id);
    emit visitorChanged();
}

void VisitorPage::onApprove()
{
    Visitor visitor;
    if (!selectedVisitor(&visitor) || visitor.status != 0) {
        return;
    }

    const QString question = QStringLiteral("确定通过访客「%1」的预约吗？\n通过后将生成临时授权码，有效期为 %2 至 %3。")
                                 .arg(visitor.name, visitor.validFrom.left(16), visitor.validTo.left(16));
    if (QMessageBox::question(this, QStringLiteral("审核通过"), question) != QMessageBox::Yes) {
        return;
    }

    Visitor reviewed;
    QString error;
    if (!VisitorDao::review(visitor.id, true, &reviewed, &error)) {
        QMessageBox::warning(this, QStringLiteral("审核失败"), error);
        return;
    }

    QMessageBox::information(
        this,
        QStringLiteral("审核通过"),
        QStringLiteral("已通过访客「%1」的预约。\n\n临时授权码：%2\n有效期：%3 至 %4\n\n访客可在「门禁通行」页选择「访客通行」，输入授权码开门。")
            .arg(reviewed.name, reviewed.passCode, reviewed.validFrom.left(16), reviewed.validTo.left(16)));

    refresh();
    selectVisitorById(reviewed.id);
    emit visitorChanged();
}

void VisitorPage::onReject()
{
    Visitor visitor;
    if (!selectedVisitor(&visitor) || visitor.status != 0) {
        return;
    }

    const QString question = QStringLiteral("确定拒绝访客「%1」的预约吗？").arg(visitor.name);
    if (QMessageBox::question(this, QStringLiteral("拒绝预约"), question) != QMessageBox::Yes) {
        return;
    }

    Visitor reviewed;
    QString error;
    if (!VisitorDao::review(visitor.id, false, &reviewed, &error)) {
        QMessageBox::warning(this, QStringLiteral("操作失败"), error);
        return;
    }

    refresh();
    selectVisitorById(reviewed.id);
    emit visitorChanged();
}

void VisitorPage::onSearchChanged(const QString &)
{
    refresh();
}

void VisitorPage::onExpireTick()
{
    if (VisitorDao::expireOverdue() > 0) {
        refresh();
        emit visitorChanged();
    }
}

void VisitorPage::updateActionState()
{
    Visitor visitor;
    const bool hasSelection = selectedVisitor(&visitor);
    const bool pending = hasSelection && visitor.status == 0;
    m_approveBtn->setEnabled(pending);
    m_rejectBtn->setEnabled(pending);
}

bool VisitorPage::selectedVisitor(Visitor *out) const
{
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    if (rows.isEmpty()) {
        return false;
    }
    const int row = rows.first().row();
    if (row < 0 || row >= m_model->rowCount()) {
        return false;
    }
    if (out) {
        *out = m_model->visitorAt(row);
    }
    return true;
}

void VisitorPage::selectVisitorById(int id)
{
    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (m_model->visitorAt(row).id == id) {
            m_table->selectRow(row);
            break;
        }
    }
}
