#include "monitorpage.h"

#include "net/devicelink.h"
#include "net/doorsimulator.h"

#include <QCheckBox>
#include <QColor>
#include <QDateTime>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

namespace {
const int kMaxFrameRows = 300;
}

MonitorPage::MonitorPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void MonitorPage::setCommObjects(DeviceLink *link, DoorSimulator *sim)
{
    m_link = link;
    m_sim = sim;

    if (m_link) {
        connect(m_link, &DeviceLink::frameSent, this, &MonitorPage::onFrameSent);
        connect(m_link, &DeviceLink::frameReceived, this, &MonitorPage::onFrameReceived);
        connect(m_link, &DeviceLink::messageReceived, this, &MonitorPage::onDeviceMessage);
        connect(m_link, &DeviceLink::logMessage, this, &MonitorPage::onLogFromLink);
        connect(m_link, &DeviceLink::connectedChanged, this, [this](bool connected) {
            m_connected = connected;
            if (!connected) {
                m_online = false;
                m_heartbeatLabel->setText(QStringLiteral("最近心跳：—"));
                m_heartbeatLabel->setStyleSheet(QString());
            }
            updateLinkState();
        });
        connect(m_link, &DeviceLink::deviceOnlineChanged, this, [this](bool online) {
            m_online = online;
            updateLinkState();
        });
        connect(m_link, &DeviceLink::heartbeatTimeout, this, [this]() {
            m_heartbeatLabel->setText(QStringLiteral("最近心跳：超时，设备判定离线"));
            m_heartbeatLabel->setStyleSheet(QStringLiteral("color: #ff8a8a;"));
        });
        connect(m_link, &DeviceLink::duplicateIgnored, this, [this](quint32, const QString &) {
            ++m_duplicateCount;
            updateCounters();
        });
    }
    if (m_sim) {
        connect(m_sim, &DoorSimulator::logMessage, this, &MonitorPage::onLogFromSim);
    }

    updateLinkState();
    updateCounters();
}

void MonitorPage::setupUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(12);

    QLabel *title = new QLabel(QStringLiteral("通信监控"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    layout->addWidget(createStatusCard());

    QHBoxLayout *contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(14);
    contentLayout->addWidget(createFrameCard(), 1);

    // 右侧：故障注入 + 通信日志
    QWidget *rightColumn = new QWidget(this);
    rightColumn->setFixedWidth(300);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightColumn);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(12);
    rightLayout->addWidget(createFaultCard());
    rightLayout->addWidget(createLogCard(), 1);
    contentLayout->addWidget(rightColumn);

    layout->addLayout(contentLayout, 1);
}

QWidget *MonitorPage::createStatusCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    QHBoxLayout *row = new QHBoxLayout(card);
    row->setContentsMargins(16, 12, 16, 12);
    row->setSpacing(20);

    m_stateLabel = new QLabel(card);
    m_stateLabel->setObjectName(QStringLiteral("monitorStateLabel"));
    row->addWidget(m_stateLabel);

    m_heartbeatLabel = new QLabel(card);
    m_heartbeatLabel->setObjectName(QStringLiteral("monitorMetaLabel"));
    m_heartbeatLabel->setText(QStringLiteral("最近心跳：—"));
    row->addWidget(m_heartbeatLabel);

    row->addStretch();

    m_counterLabel = new QLabel(card);
    m_counterLabel->setObjectName(QStringLiteral("monitorMetaLabel"));
    row->addWidget(m_counterLabel);

    return card;
}

QWidget *MonitorPage::createFrameCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 14, 16, 14);
    cardLayout->setSpacing(10);

    QHBoxLayout *headRow = new QHBoxLayout;
    QLabel *cardTitle = new QLabel(QStringLiteral("实时报文"), card);
    cardTitle->setObjectName(QStringLiteral("cardTitle"));
    m_frameCountLabel = new QLabel(QStringLiteral("共 0 条"), card);
    m_frameCountLabel->setObjectName(QStringLiteral("countLabel"));
    QPushButton *clearBtn = new QPushButton(QStringLiteral("清空报文"), card);
    connect(clearBtn, &QPushButton::clicked, this, &MonitorPage::onClearFrames);
    headRow->addWidget(cardTitle);
    headRow->addWidget(m_frameCountLabel);
    headRow->addStretch();
    headRow->addWidget(clearBtn);
    cardLayout->addLayout(headRow);

    m_frameTable = new QTableWidget(0, 6, card);
    m_frameTable->setObjectName(QStringLiteral("frameTable"));
    m_frameTable->setHorizontalHeaderLabels({QStringLiteral("时间"), QStringLiteral("方向"),
                                             QStringLiteral("类型"), QStringLiteral("seq"),
                                             QStringLiteral("耗时(ms)"), QStringLiteral("报文内容")});
    m_frameTable->verticalHeader()->setVisible(false);
    m_frameTable->verticalHeader()->setDefaultSectionSize(28);
    m_frameTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_frameTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_frameTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_frameTable->setShowGrid(false);
    m_frameTable->setAlternatingRowColors(true);
    m_frameTable->setWordWrap(false);
    m_frameTable->horizontalHeader()->setHighlightSections(false);
    m_frameTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_frameTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    m_frameTable->horizontalHeader()->setStretchLastSection(true);
    cardLayout->addWidget(m_frameTable, 1);

    return card;
}

QWidget *MonitorPage::createFaultCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 14, 16, 14);
    cardLayout->setSpacing(10);

    QLabel *cardTitle = new QLabel(QStringLiteral("故障注入"), card);
    cardTitle->setObjectName(QStringLiteral("cardTitle"));
    cardLayout->addWidget(cardTitle);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(10);

    m_offlineCheck = new QCheckBox(QStringLiteral("模拟设备离线"), card);
    connect(m_offlineCheck, &QCheckBox::toggled, this, &MonitorPage::onOfflineToggled);
    form->addRow(QStringLiteral("设备状态"), m_offlineCheck);

    m_delaySpin = new QSpinBox(card);
    m_delaySpin->setRange(0, 5000);
    m_delaySpin->setSingleStep(100);
    m_delaySpin->setSuffix(QStringLiteral(" ms"));
    m_delaySpin->setValue(0);
    connect(m_delaySpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MonitorPage::onDelayChanged);
    form->addRow(QStringLiteral("响应延迟"), m_delaySpin);

    m_dropRateSpin = new QSpinBox(card);
    m_dropRateSpin->setRange(0, 100);
    m_dropRateSpin->setSingleStep(10);
    m_dropRateSpin->setSuffix(QStringLiteral(" %"));
    m_dropRateSpin->setValue(0);
    connect(m_dropRateSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MonitorPage::onDropRateChanged);
    form->addRow(QStringLiteral("随机丢包率"), m_dropRateSpin);

    m_errorCodeSpin = new QSpinBox(card);
    m_errorCodeSpin->setRange(0, 999);
    m_errorCodeSpin->setSpecialValueText(QStringLiteral("关闭"));
    m_errorCodeSpin->setValue(0);
    connect(m_errorCodeSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MonitorPage::onErrorCodeChanged);
    form->addRow(QStringLiteral("强制错误码"), m_errorCodeSpin);

    cardLayout->addLayout(form);

    QHBoxLayout *btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    QPushButton *dropNextBtn = new QPushButton(QStringLiteral("丢弃下 1 条命令"), card);
    connect(dropNextBtn, &QPushButton::clicked, this, &MonitorPage::onDropNextClicked);
    QPushButton *resetBtn = new QPushButton(QStringLiteral("恢复默认"), card);
    connect(resetBtn, &QPushButton::clicked, this, &MonitorPage::onResetFaults);
    btnRow->addWidget(dropNextBtn);
    btnRow->addWidget(resetBtn);
    cardLayout->addLayout(btnRow);

    QLabel *hint = new QLabel(
        QStringLiteral("故障由内置虚拟门锁执行：离线会断开连接并停止监听，恢复后上位机自动重连；丢包使命令无应答，触发 2 秒超时重试。"),
        card);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    cardLayout->addWidget(hint);

    return card;
}

QWidget *MonitorPage::createLogCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 14, 16, 14);
    cardLayout->setSpacing(10);

    QLabel *cardTitle = new QLabel(QStringLiteral("通信日志"), card);
    cardTitle->setObjectName(QStringLiteral("cardTitle"));
    cardLayout->addWidget(cardTitle);

    m_logEdit = new QPlainTextEdit(card);
    m_logEdit->setObjectName(QStringLiteral("monitorLog"));
    m_logEdit->setReadOnly(true);
    m_logEdit->setMaximumBlockCount(300);
    m_logEdit->setPlaceholderText(QStringLiteral("连接、心跳、故障注入等事件日志…"));
    cardLayout->addWidget(m_logEdit, 1);

    return card;
}

void MonitorPage::appendFrameRow(const QString &direction, const QString &json, bool received)
{
    ProtocolMessage message;
    QString decodeError;
    const bool valid = Protocol::decode(json.toUtf8(), &message, &decodeError);

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const QString timeText = QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz"));
    QString typeText = QStringLiteral("非法报文");
    QString seqText = QStringLiteral("—");
    QString elapsedText = QStringLiteral("—");

    if (valid) {
        typeText = message.msgType;
        seqText = QString::number(message.seq);
    }

    if (received) {
        ++m_recvFrames;
        if (!valid) {
            ++m_invalidFrames;
        } else if (message.msgType == QLatin1String("ack")) {
            const auto it = m_sentMs.constFind(message.seq);
            if (it != m_sentMs.constEnd()) {
                elapsedText = QString::number(nowMs - it.value());
                m_sentMs.remove(message.seq);
            }
        }
    } else {
        ++m_sentFrames;
        // 只记录首次发送时刻，重试重发不覆盖，耗时体现完整处理时间
        if (valid && Protocol::isHostToDevice(message.msgType) && !m_sentMs.contains(message.seq)) {
            m_sentMs.insert(message.seq, nowMs);
        }
    }

    const int row = m_frameTable->rowCount();
    m_frameTable->insertRow(row);

    QStringList cells;
    cells << timeText << direction << typeText << seqText << elapsedText;
    cells << (valid ? json : QStringLiteral("[%1] %2").arg(decodeError, json));

    const QColor sentColor(0x7f, 0xb8, 0xff);
    const QColor recvColor(0xd6, 0xde, 0xe8);
    const QColor invalidColor(0xff, 0x8a, 0x8a);
    const QColor invalidBg(0x3a, 0x22, 0x22);

    for (int col = 0; col < cells.size(); ++col) {
        QTableWidgetItem *item = new QTableWidgetItem(cells.at(col));
        item->setToolTip(cells.at(col));
        if (!valid) {
            item->setForeground(invalidColor);
            item->setBackground(invalidBg);
        } else if (!received) {
            item->setForeground(sentColor);
        } else {
            item->setForeground(recvColor);
        }
        if (col == 1 || col == 2 || col == 3 || col == 4) {
            item->setTextAlignment(Qt::AlignCenter);
        }
        m_frameTable->setItem(row, col, item);
    }

    while (m_frameTable->rowCount() > kMaxFrameRows) {
        m_frameTable->removeRow(0);
    }
    m_frameTable->scrollToBottom();

    m_frameCountLabel->setText(QStringLiteral("共 %1 条").arg(m_frameTable->rowCount()));
    updateCounters();
}

void MonitorPage::appendLog(const QString &source, const QString &text)
{
    m_logEdit->appendPlainText(QStringLiteral("[%1] [%2] %3")
                                   .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")), source, text));
}

void MonitorPage::updateLinkState()
{
    if (!m_stateLabel) {
        return;
    }
    if (m_connected && m_online) {
        m_stateLabel->setText(QStringLiteral("● 门锁在线  127.0.0.1:9100"));
        m_stateLabel->setStyleSheet(QStringLiteral("color: #6fd07a; font-weight: bold;"));
    } else if (m_connected) {
        m_stateLabel->setText(QStringLiteral("● 已连接，等待心跳  127.0.0.1:9100"));
        m_stateLabel->setStyleSheet(QStringLiteral("color: #e6c15a; font-weight: bold;"));
    } else {
        m_stateLabel->setText(QStringLiteral("● 门锁离线，自动重连中…"));
        m_stateLabel->setStyleSheet(QStringLiteral("color: #ff8a8a; font-weight: bold;"));
    }
}

void MonitorPage::updateCounters()
{
    if (!m_counterLabel) {
        return;
    }
    m_counterLabel->setText(QStringLiteral("发送 %1 · 接收 %2 · 非法帧 %3 · 重复丢弃 %4")
                                .arg(m_sentFrames)
                                .arg(m_recvFrames)
                                .arg(m_invalidFrames)
                                .arg(m_duplicateCount));
}

void MonitorPage::onFrameSent(const QString &json)
{
    appendFrameRow(QStringLiteral("发送 →"), json, false);
}

void MonitorPage::onFrameReceived(const QString &json)
{
    appendFrameRow(QStringLiteral("接收 ←"), json, true);
}

void MonitorPage::onDeviceMessage(const ProtocolMessage &message)
{
    if (message.msgType == QLatin1String("heartbeat")) {
        m_heartbeatLabel->setText(QStringLiteral("最近心跳：%1 · 正常")
                                      .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))));
        m_heartbeatLabel->setStyleSheet(QStringLiteral("color: #6fd07a;"));
    }
}

void MonitorPage::onLogFromLink(const QString &text)
{
    appendLog(QStringLiteral("上位机"), text);
}

void MonitorPage::onLogFromSim(const QString &text)
{
    appendLog(QStringLiteral("虚拟门锁"), text);
}

void MonitorPage::onClearFrames()
{
    m_frameTable->setRowCount(0);
    m_frameCountLabel->setText(QStringLiteral("共 0 条"));
}

void MonitorPage::onOfflineToggled(bool checked)
{
    if (!m_sim) {
        return;
    }
    DoorSimulator *sim = m_sim;
    QMetaObject::invokeMethod(sim, [sim, checked]() { sim->setOffline(checked); }, Qt::QueuedConnection);
}

void MonitorPage::onDelayChanged(int ms)
{
    if (!m_sim) {
        return;
    }
    DoorSimulator *sim = m_sim;
    QMetaObject::invokeMethod(sim, [sim, ms]() { sim->setResponseDelayMs(ms); }, Qt::QueuedConnection);
}

void MonitorPage::onDropRateChanged(int percent)
{
    if (!m_sim) {
        return;
    }
    DoorSimulator *sim = m_sim;
    QMetaObject::invokeMethod(sim, [sim, percent]() { sim->setDropRatePercent(percent); }, Qt::QueuedConnection);
}

void MonitorPage::onDropNextClicked()
{
    if (!m_sim) {
        return;
    }
    DoorSimulator *sim = m_sim;
    QMetaObject::invokeMethod(sim, [sim]() { sim->setDropNextCommands(1); }, Qt::QueuedConnection);
}

void MonitorPage::onErrorCodeChanged(int code)
{
    if (!m_sim) {
        return;
    }
    DoorSimulator *sim = m_sim;
    QMetaObject::invokeMethod(sim, [sim, code]() { sim->setForceErrorCode(code); }, Qt::QueuedConnection);
}

void MonitorPage::onResetFaults()
{
    {
        const QSignalBlocker blockOffline(m_offlineCheck);
        const QSignalBlocker blockDelay(m_delaySpin);
        const QSignalBlocker blockDrop(m_dropRateSpin);
        const QSignalBlocker blockError(m_errorCodeSpin);
        m_offlineCheck->setChecked(false);
        m_delaySpin->setValue(0);
        m_dropRateSpin->setValue(0);
        m_errorCodeSpin->setValue(0);
    }
    if (!m_sim) {
        return;
    }
    DoorSimulator *sim = m_sim;
    QMetaObject::invokeMethod(sim, [sim]() {
        sim->setOffline(false);
        sim->setResponseDelayMs(0);
        sim->setDropRatePercent(0);
        sim->setDropNextCommands(0);
        sim->setForceErrorCode(0);
    }, Qt::QueuedConnection);
}
