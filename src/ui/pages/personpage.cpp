#include "personpage.h"

#include "core/model/persontablemodel.h"
#include "data/dao/persondao.h"
#include "ui/dialogs/persondialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

PersonPage::PersonPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refresh();
}

void PersonPage::setupUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    // 标题行
    QHBoxLayout *titleRow = new QHBoxLayout;
    QLabel *title = new QLabel(QStringLiteral("人员管理"), this);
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
    m_searchEdit->setPlaceholderText(QStringLiteral("按工号 / 姓名 / 部门搜索"));
    m_searchEdit->setClearButtonEnabled(true);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &PersonPage::onSearchChanged);
    toolbar->addWidget(m_searchEdit);
    toolbar->addStretch();

    QPushButton *addBtn = new QPushButton(QStringLiteral("新增人员"), this);
    addBtn->setProperty("accent", true);
    connect(addBtn, &QPushButton::clicked, this, &PersonPage::onAdd);

    m_editBtn = new QPushButton(QStringLiteral("编辑"), this);
    connect(m_editBtn, &QPushButton::clicked, this, &PersonPage::onEdit);

    m_toggleBtn = new QPushButton(QStringLiteral("停用"), this);
    connect(m_toggleBtn, &QPushButton::clicked, this, &PersonPage::onToggleStatus);

    QPushButton *refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
    connect(refreshBtn, &QPushButton::clicked, this, &PersonPage::refresh);

    toolbar->addWidget(addBtn);
    toolbar->addWidget(m_editBtn);
    toolbar->addWidget(m_toggleBtn);
    toolbar->addWidget(refreshBtn);
    layout->addLayout(toolbar);

    // 表格
    m_model = new PersonTableModel(this);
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
    m_table->horizontalHeader()->setSectionResizeMode(PersonTableModel::ColStatus, QHeaderView::ResizeToContents);
    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &PersonPage::updateActionState);
    connect(m_table, &QTableView::doubleClicked, this, &PersonPage::onEdit);
    layout->addWidget(m_table, 1);

    updateActionState();
}

void PersonPage::refresh()
{
    m_model->reload(m_searchEdit->text());
    m_countLabel->setText(QStringLiteral("共 %1 人").arg(m_model->personCount()));
    updateActionState();
}

void PersonPage::onAdd()
{
    PersonDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    Person person = dialog.person();
    QString error;
    if (!PersonDao::insert(&person, dialog.password(), &error)) {
        QMessageBox::warning(this, QStringLiteral("新增失败"), error);
        return;
    }

    refresh();
    // 选中新增的那一行
    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (m_model->personAt(row).id == person.id) {
            m_table->selectRow(row);
            break;
        }
    }
    emit personChanged();
}

void PersonPage::onEdit()
{
    Person origin;
    if (!selectedPerson(&origin)) {
        return;
    }

    PersonDialog dialog(this);
    dialog.setPerson(origin);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    Person updated = dialog.person();
    updated.status = origin.status;
    updated.createdAt = origin.createdAt;

    QString error;
    if (!PersonDao::update(&updated, dialog.password(), &error)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        return;
    }

    refresh();
    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (m_model->personAt(row).id == updated.id) {
            m_table->selectRow(row);
            break;
        }
    }
    emit personChanged();
}

void PersonPage::onToggleStatus()
{
    Person person;
    if (!selectedPerson(&person)) {
        return;
    }

    const bool disabling = (person.status == 1);
    const QString actionText = disabling ? QStringLiteral("停用") : QStringLiteral("启用");
    const QString question = disabling
        ? QStringLiteral("确定停用「%1（%2）」吗？停用后该人员将无法通过门禁核验。")
              .arg(person.name, person.empNo)
        : QStringLiteral("确定启用「%1（%2）」吗？").arg(person.name, person.empNo);

    if (QMessageBox::question(this, actionText + QStringLiteral("确认"), question) != QMessageBox::Yes) {
        return;
    }

    QString error;
    if (!PersonDao::setStatus(person.id, disabling ? 0 : 1, &error)) {
        QMessageBox::warning(this, actionText + QStringLiteral("失败"), error);
        return;
    }

    refresh();
    for (int row = 0; row < m_model->rowCount(); ++row) {
        if (m_model->personAt(row).id == person.id) {
            m_table->selectRow(row);
            break;
        }
    }
    emit personChanged();
}

void PersonPage::onSearchChanged(const QString &)
{
    refresh();
}

void PersonPage::updateActionState()
{
    Person person;
    const bool hasSelection = selectedPerson(&person);
    m_editBtn->setEnabled(hasSelection);
    m_toggleBtn->setEnabled(hasSelection);
    m_toggleBtn->setText(hasSelection && person.status == 0 ? QStringLiteral("启用") : QStringLiteral("停用"));
}

bool PersonPage::selectedPerson(Person *out) const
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
        *out = m_model->personAt(row);
    }
    return true;
}
