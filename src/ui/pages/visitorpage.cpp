#include "visitorpage.h"

#include <QLabel>
#include <QVBoxLayout>

VisitorPage::VisitorPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("访客预约"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    QLabel *hint = new QLabel(QStringLiteral("访客登记、预约时段、审核与临时授权码将在此管理。"), this);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    layout->addStretch();
}
