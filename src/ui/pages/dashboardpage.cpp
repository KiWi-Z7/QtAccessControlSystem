#include "dashboardpage.h"

#include "data/dao/alertdao.h"
#include "data/dao/passrecorddao.h"
#include "data/dao/visitordao.h"
#include "net/devicelink.h"

#include <QColor>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QString alertTypeText(const QString &type)
{
    if (type == QLatin1String("device_offline")) return QStringLiteral("设备离线");
    if (type == QLatin1String("device_online")) return QStringLiteral("设备恢复");
    if (type == QLatin1String("heartbeat_timeout")) return QStringLiteral("心跳超时");
    if (type == QLatin1String("command_failed")) return QStringLiteral("命令失败");
    if (type == QLatin1String("invalid_frame")) return QStringLiteral("非法报文");
    if (type == QLatin1String("door_error")) return QStringLiteral("门锁错误");
    return type;
}

QColor alertLevelColor(const QString &level)
{
    if (level == QLatin1String("error")) return QColor(0xff, 0x8a, 0x8a);
    if (level == QLatin1String("warning")) return QColor(0xe6, 0xc1, 0x5a);
    return QColor(0x7f, 0xb8, 0xff);
}

} // namespace

DashboardPage::DashboardPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refresh();

    // 每 2 秒自动刷新统计与告警
    m_timer = new QTimer(this);
    m_timer->setInterval(2000);
    connect(m_timer, &QTimer::timeout, this, &DashboardPage::refresh);
    m_timer->start();
}

void DashboardPage::setDeviceLink(DeviceLink *link)
{
    m_link = link;
    if (m_link) {
        connect(m_link, &DeviceLink::connectedChanged, this, [this](bool connected) {
            m_connected = connected;
            if (!connected) {
                m_online = false;
            }
            updateDeviceCard();
        });
        connect(m_link, &DeviceLink::deviceOnlineChanged, this, [this](bool online) {
            m_online = online;
            updateDeviceCard();
        });
    }
    updateDeviceCard();
}

void DashboardPage::setupUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    QLabel *title = new QLabel(QStringLiteral("总览看板"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    // 统计卡片行
    QHBoxLayout *cardRow = new QHBoxLayout;
    cardRow->setSpacing(14);
    cardRow->addWidget(createDeviceCard(), 1);
    cardRow->addWidget(createStatCard(QStringLiteral("今日通行数"),
                                      QStringLiteral("今日核验通过并成功开门的次数"),
                                      &m_allowValue), 1);
    cardRow->addWidget(createStatCard(QStringLiteral("今日拒绝数"),
                                      QStringLiteral("含密码错误、授权过期、设备异常等"),
                                      &m_denyValue), 1);
    cardRow->addWidget(createStatCard(QStringLiteral("访客有效授权"),
                                      QStringLiteral("已通过审核且处于有效期内的访客"),
                                      &m_visitorValue), 1);
    layout->addLayout(cardRow);

    layout->addWidget(createAlertCard(), 1);
}

QWidget *DashboardPage::createDeviceCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(8);

    QLabel *cardTitle = new QLabel(QStringLiteral("门禁设备"), card);
    cardTitle->setObjectName(QStringLiteral("statTitle"));
    cardLayout->addWidget(cardTitle);

    m_deviceStateLabel = new QLabel(QStringLiteral("● 连接中…"), card);
    m_deviceStateLabel->setObjectName(QStringLiteral("statState"));
    cardLayout->addWidget(m_deviceStateLabel);

    QLabel *meta = new QLabel(QStringLiteral("1号门禁 · 127.0.0.1:9100"), card);
    meta->setObjectName(QStringLiteral("pageHint"));
    cardLayout->addWidget(meta);

    cardLayout->addStretch();
    return card;
}

QWidget *DashboardPage::createStatCard(const QString &title, const QString &subText, QLabel **valueOut)
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(6);

    QLabel *cardTitle = new QLabel(title, card);
    cardTitle->setObjectName(QStringLiteral("statTitle"));
    cardLayout->addWidget(cardTitle);

    QLabel *value = new QLabel(QStringLiteral("0"), card);
    value->setObjectName(QStringLiteral("statValue"));
    cardLayout->addWidget(value);

    QLabel *sub = new QLabel(subText, card);
    sub->setObjectName(QStringLiteral("pageHint"));
    sub->setWordWrap(true);
    cardLayout->addWidget(sub);

    cardLayout->addStretch();
    if (valueOut) {
        *valueOut = value;
    }
    return card;
}

QWidget *DashboardPage::createAlertCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(10);

    QHBoxLayout *headRow = new QHBoxLayout;
    QLabel *cardTitle = new QLabel(QStringLiteral("最近告警"), card);
    cardTitle->setObjectName(QStringLiteral("cardTitle"));
    m_alertCountLabel = new QLabel(QStringLiteral("暂无告警"), card);
    m_alertCountLabel->setObjectName(QStringLiteral("countLabel"));
    m_ackBtn = new QPushButton(QStringLiteral("确认选中"), card);
    connect(m_ackBtn, &QPushButton::clicked, this, &DashboardPage::onAckSelected);
    m_ackAllBtn = new QPushButton(QStringLiteral("全部确认"), card);
    connect(m_ackAllBtn, &QPushButton::clicked, this, &DashboardPage::onAckAll);
    QPushButton *refreshBtn = new QPushButton(QStringLiteral("刷新"), card);
    connect(refreshBtn, &QPushButton::clicked, this, &DashboardPage::refresh);

    headRow->addWidget(cardTitle);
    headRow->addWidget(m_alertCountLabel);
    headRow->addStretch();
    headRow->addWidget(m_ackBtn);
    headRow->addWidget(m_ackAllBtn);
    headRow->addWidget(refreshBtn);
    cardLayout->addLayout(headRow);

    m_alertTable = new QTableWidget(0, 5, card);
    m_alertTable->setObjectName(QStringLiteral("alertTable"));
    m_alertTable->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("级别"),
                                             QStringLiteral("类型"), QStringLiteral("内容"),
                                             QStringLiteral("状态")});
    m_alertTable->verticalHeader()->setVisible(false);
    m_alertTable->verticalHeader()->setDefaultSectionSize(30);
    m_alertTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_alertTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_alertTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_alertTable->setShowGrid(false);
    m_alertTable->setAlternatingRowColors(true);
    m_alertTable->horizontalHeader()->setHighlightSections(false);
    m_alertTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_alertTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
    m_alertTable->horizontalHeader()->setStretchLastSection(false);
    cardLayout->addWidget(m_alertTable, 1);

    return card;
}

void DashboardPage::refresh()
{
    updateDeviceCard();
    updateStats();
    updateAlerts();
    const int unacked = AlertDao::unackedCount();
    m_ackAllBtn->setEnabled(unacked > 0);
}

void DashboardPage::updateDeviceCard()
{
    if (!m_deviceStateLabel) {
        return;
    }
    if (m_link && m_connected && m_online) {
        m_deviceStateLabel->setText(QStringLiteral("● 在线"));
        m_deviceStateLabel->setStyleSheet(QStringLiteral("color: #6fd07a;"));
    } else if (m_link && m_connected) {
        m_deviceStateLabel->setText(QStringLiteral("● 连接中…"));
        m_deviceStateLabel->setStyleSheet(QStringLiteral("color: #e6c15a;"));
    } else {
        m_deviceStateLabel->setText(QStringLiteral("● 离线"));
        m_deviceStateLabel->setStyleSheet(QStringLiteral("color: #ff8a8a;"));
    }
}

void DashboardPage::updateStats()
{
    m_allowValue->setText(QString::number(PassRecordDao::countToday(QStringLiteral("allow"))));
    m_denyValue->setText(QString::number(PassRecordDao::countToday(QStringLiteral("deny"))));
    m_visitorValue->setText(QString::number(VisitorDao::countActive()));
}

void DashboardPage::updateAlerts()
{
    const QVector<Alert> alerts = AlertDao::list(20);
    const int unacked = AlertDao::unackedCount();
    if (alerts.isEmpty()) {
        m_alertCountLabel->setText(QStringLiteral("暂无告警"));
    } else {
        m_alertCountLabel->setText(QStringLiteral("未处理 %1 条").arg(unacked));
    }

    m_alertTable->setRowCount(alerts.size());
    for (int row = 0; row < alerts.size(); ++row) {
        const Alert &a = alerts.at(row);
        QStringList cells;
        cells << a.ts.left(19) << Alert::levelText(a.level) << alertTypeText(a.type) << a.message
              << (a.acked ? QStringLiteral("已确认") : QStringLiteral("未处理"));

        for (int col = 0; col < cells.size(); ++col) {
            QTableWidgetItem *item = new QTableWidgetItem(cells.at(col));
            item->setToolTip(a.message);
            if (col == 1) {
                item->setForeground(alertLevelColor(a.level));
                item->setTextAlignment(Qt::AlignCenter);
            } else if (col == 4) {
                item->setForeground(a.acked ? QColor(0x8b, 0x95, 0xa3) : QColor(0xe6, 0xc1, 0x5a));
                item->setTextAlignment(Qt::AlignCenter);
            } else if (col == 0 || col == 2) {
                item->setTextAlignment(Qt::AlignCenter);
            }
            if (col == 0) {
                item->setData(Qt::UserRole, a.id);
            }
            m_alertTable->setItem(row, col, item);
        }
    }
}

void DashboardPage::onAckSelected()
{
    const int row = m_alertTable->currentRow();
    if (row < 0 || !m_alertTable->item(row, 0)) {
        QMessageBox::information(this, QStringLiteral("确认告警"), QStringLiteral("请先在列表中选择一条告警。"));
        return;
    }
    const int id = m_alertTable->item(row, 0)->data(Qt::UserRole).toInt();
    AlertDao::acknowledge(id);
    refresh();
}

void DashboardPage::onAckAll()
{
    AlertDao::acknowledgeAll();
    refresh();
}
