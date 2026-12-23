#include "monitorpage.h"

#include <QLabel>
#include <QVBoxLayout>

MonitorPage::MonitorPage(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("通信监控"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    QLabel *hint = new QLabel(QStringLiteral("实时收发报文、心跳状态与故障注入开关将在此展示。"), this);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    layout->addWidget(hint);

    layout->addStretch();
}
