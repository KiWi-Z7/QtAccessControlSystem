#include "personpage.h"

#include <QLabel>
#include <QVBoxLayout>

PersonPage::PersonPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("人员管理"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    QLabel *hint = new QLabel(QStringLiteral("员工登记、编辑、停用与查询将在此完成。"), this);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    layout->addStretch();
}
