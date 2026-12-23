#include "recordpage.h"

#include <QLabel>
#include <QVBoxLayout>

RecordPage::RecordPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("通行记录"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    QLabel *hint = new QLabel(QStringLiteral("通行记录筛选、抓拍缩略图与 CSV 导出将在此展示。"), this);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    layout->addStretch();
}
