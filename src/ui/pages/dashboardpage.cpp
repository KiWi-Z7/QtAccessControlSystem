#include "dashboardpage.h"

#include <QLabel>
#include <QVBoxLayout>

DashboardPage::DashboardPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("总览看板"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    QLabel *hint = new QLabel(QStringLiteral("设备状态、今日通行统计与最近告警将在此展示。"), this);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    layout->addStretch();
}
