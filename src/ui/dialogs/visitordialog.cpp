#include "visitordialog.h"

#include <QDateTime>
#include <QDateTimeEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>

VisitorDialog::VisitorDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
}

void VisitorDialog::setupUi()
{
    setWindowTitle(QStringLiteral("新增访客预约"));
    setModal(true);
    setMinimumWidth(460);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("请输入访客姓名"));
    form->addRow(QStringLiteral("访客姓名 *"), m_nameEdit);

    m_phoneEdit = new QLineEdit(this);
    m_phoneEdit->setPlaceholderText(QStringLiteral("选填，例如 13800000000"));
    form->addRow(QStringLiteral("手机号"), m_phoneEdit);

    m_hostEdit = new QLineEdit(this);
    m_hostEdit->setPlaceholderText(QStringLiteral("选填，被访员工姓名或工号"));
    form->addRow(QStringLiteral("被访人"), m_hostEdit);

    const QDateTime now = QDateTime::currentDateTime();
    const QString fmt = QString::fromLatin1(VisitorDao::kDateTimeFormat()).left(16);

    m_fromEdit = new QDateTimeEdit(now, this);
    m_fromEdit->setDisplayFormat(fmt);
    m_fromEdit->setCalendarPopup(true);
    form->addRow(QStringLiteral("生效时间 *"), m_fromEdit);

    m_toEdit = new QDateTimeEdit(now.addSecs(4 * 3600), this);
    m_toEdit->setDisplayFormat(fmt);
    m_toEdit->setCalendarPopup(true);
    form->addRow(QStringLiteral("失效时间 *"), m_toEdit);

    root->addLayout(form);

    QLabel *hint = new QLabel(QStringLiteral("提交后状态为「待审核」，需在列表中审核通过才会生成临时授权码。"), this);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    root->addWidget(hint);

    QHBoxLayout *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    QPushButton *cancelBtn = new QPushButton(QStringLiteral("取消"), this);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    QPushButton *saveBtn = new QPushButton(QStringLiteral("提交预约"), this);
    saveBtn->setProperty("accent", true);
    saveBtn->setDefault(true);
    connect(saveBtn, &QPushButton::clicked, this, &VisitorDialog::onConfirm);
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    root->addLayout(btnRow);
}

Visitor VisitorDialog::visitor() const
{
    const QString fmt = QLatin1String(VisitorDao::kDateTimeFormat());
    Visitor v;
    v.name = m_nameEdit->text().trimmed();
    v.phone = m_phoneEdit->text().trimmed();
    v.host = m_hostEdit->text().trimmed();
    v.validFrom = m_fromEdit->dateTime().toString(fmt);
    v.validTo = m_toEdit->dateTime().toString(fmt);
    return v;
}

void VisitorDialog::onConfirm()
{
    QString error;
    if (!validate(&error)) {
        QMessageBox::warning(this, QStringLiteral("输入有误"), error);
        return;
    }
    accept();
}

bool VisitorDialog::validate(QString *error) const
{
    const QString name = m_nameEdit->text().trimmed();
    const QString phone = m_phoneEdit->text().trimmed();
    const QDateTime from = m_fromEdit->dateTime();
    const QDateTime to = m_toEdit->dateTime();
    const QDateTime now = QDateTime::currentDateTime();

    if (name.isEmpty()) {
        *error = QStringLiteral("访客姓名不能为空。");
        return false;
    }
    if (!phone.isEmpty()) {
        bool digitsOnly = true;
        for (const QChar &ch : phone) {
            if (!ch.isDigit()) {
                digitsOnly = false;
                break;
            }
        }
        if (!digitsOnly || phone.size() < 7) {
            *error = QStringLiteral("手机号格式不正确，应为 7 位以上数字（或留空）。");
            return false;
        }
    }
    if (to <= from) {
        *error = QStringLiteral("失效时间必须晚于生效时间。");
        return false;
    }
    if (to <= now) {
        *error = QStringLiteral("失效时间必须晚于当前时间。");
        return false;
    }
    return true;
}
