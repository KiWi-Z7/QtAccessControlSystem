#include "accesspage.h"

#include "net/devicelink.h"
#include "ui/widgets/camerawidget.h"

#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariant>

AccessPage::AccessPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    m_camera->start();
    setFeedback(QStringLiteral("idle"), QStringLiteral("等待核验：请输入工号与密码"));
}

void AccessPage::setDeviceLink(DeviceLink *link)
{
    m_link = link;
    if (!m_link) {
        updateLinkState();
        return;
    }
    connect(m_link, &DeviceLink::commandDispatched, this, &AccessPage::onCommandDispatched);
    connect(m_link, &DeviceLink::commandAcked, this, &AccessPage::onCommandAcked);
    connect(m_link, &DeviceLink::commandFailed, this, &AccessPage::onCommandFailed);
    connect(m_link, &DeviceLink::connectedChanged, this, [this](bool connected) {
        m_linkConnected = connected;
        if (!connected) {
            m_deviceOnline = false;
        }
        updateLinkState();
    });
    connect(m_link, &DeviceLink::deviceOnlineChanged, this, [this](bool online) {
        m_deviceOnline = online;
        updateLinkState();
    });
    updateLinkState();
}

void AccessPage::setupUi()
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(14);

    QLabel *title = new QLabel(QStringLiteral("门禁通行"), this);
    title->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title);

    QHBoxLayout *mainLayout = new QHBoxLayout;
    mainLayout->setSpacing(18);

    // 左侧：摄像头预览 + 抓拍
    QVBoxLayout *leftLayout = new QVBoxLayout;
    leftLayout->setSpacing(10);

    m_camera = new CameraWidget(this);
    connect(m_camera, &CameraWidget::snapshotSaved, this, &AccessPage::onSnapshotSaved);
    connect(m_camera, &CameraWidget::captureFailed, this, &AccessPage::onCaptureFailed);
    leftLayout->addWidget(m_camera, 1);

    QHBoxLayout *captureRow = new QHBoxLayout;
    captureRow->setSpacing(12);

    m_captureBtn = new QPushButton(QStringLiteral("抓拍留证"), this);
    m_captureBtn->setProperty("accent", true);
    m_captureBtn->setFixedHeight(36);
    connect(m_captureBtn, &QPushButton::clicked, this, &AccessPage::onCapture);
    captureRow->addWidget(m_captureBtn);

    m_snapshotInfo = new QLabel(QStringLiteral("尚未抓拍"), this);
    m_snapshotInfo->setObjectName(QStringLiteral("pageHint"));
    captureRow->addWidget(m_snapshotInfo, 1);

    m_snapshotPreview = new QLabel(this);
    m_snapshotPreview->setObjectName(QStringLiteral("snapshotPreview"));
    m_snapshotPreview->setFixedSize(128, 96);
    m_snapshotPreview->setAlignment(Qt::AlignCenter);
    m_snapshotPreview->setText(QStringLiteral("抓拍缩略图"));
    captureRow->addWidget(m_snapshotPreview);

    leftLayout->addLayout(captureRow);
    mainLayout->addLayout(leftLayout, 3);

    // 右侧：核验卡片
    mainLayout->addWidget(createVerifyCard(), 2);
    layout->addLayout(mainLayout, 1);
}

QWidget *AccessPage::createVerifyCard()
{
    QFrame *card = new QFrame(this);
    card->setObjectName(QStringLiteral("card"));

    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(22, 20, 22, 20);
    cardLayout->setSpacing(14);

    QHBoxLayout *headRow = new QHBoxLayout;
    QLabel *cardTitle = new QLabel(QStringLiteral("身份核验"), card);
    cardTitle->setObjectName(QStringLiteral("cardTitle"));
    m_linkStateLabel = new QLabel(QStringLiteral("门锁状态：连接中…"), card);
    m_linkStateLabel->setObjectName(QStringLiteral("linkStateLabel"));
    headRow->addWidget(cardTitle);
    headRow->addStretch();
    headRow->addWidget(m_linkStateLabel);
    cardLayout->addLayout(headRow);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(12);

    m_empNoEdit = new QLineEdit(card);
    m_empNoEdit->setPlaceholderText(QStringLiteral("请输入工号，如 E1001"));
    m_empNoEdit->setClearButtonEnabled(true);
    connect(m_empNoEdit, &QLineEdit::returnPressed, this, [this]() { m_passwordEdit->setFocus(); });
    form->addRow(QStringLiteral("工号"), m_empNoEdit);

    m_passwordEdit = new QLineEdit(card);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(QStringLiteral("请输入密码"));
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &AccessPage::onVerify);
    form->addRow(QStringLiteral("密码"), m_passwordEdit);

    cardLayout->addLayout(form);

    QHBoxLayout *btnRow = new QHBoxLayout;
    btnRow->setSpacing(10);
    m_verifyBtn = new QPushButton(QStringLiteral("核验并开门"), card);
    m_verifyBtn->setProperty("accent", true);
    m_verifyBtn->setMinimumHeight(38);
    connect(m_verifyBtn, &QPushButton::clicked, this, &AccessPage::onVerify);
    QPushButton *clearBtn = new QPushButton(QStringLiteral("清空"), card);
    clearBtn->setMinimumHeight(38);
    connect(clearBtn, &QPushButton::clicked, this, &AccessPage::onClear);
    btnRow->addWidget(m_verifyBtn, 2);
    btnRow->addWidget(clearBtn, 1);
    cardLayout->addLayout(btnRow);

    m_feedbackLabel = new QLabel(card);
    m_feedbackLabel->setObjectName(QStringLiteral("feedbackLabel"));
    m_feedbackLabel->setWordWrap(true);
    m_feedbackLabel->setMinimumHeight(64);
    m_feedbackLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    cardLayout->addWidget(m_feedbackLabel);

    QLabel *hint = new QLabel(
        QStringLiteral("核验结果将自动抓拍留证并写入通行记录。\n设备无响应时自动重试 2 次（每次等待 2 秒），超时后按放行失败记录。"),
        card);
    hint->setObjectName(QStringLiteral("pageHint"));
    hint->setWordWrap(true);
    cardLayout->addWidget(hint);

    cardLayout->addStretch();
    return card;
}

void AccessPage::setFeedback(const QString &state, const QString &text)
{
    if (!m_feedbackLabel) {
        return;
    }
    m_feedbackLabel->setProperty("state", state);
    m_feedbackLabel->style()->unpolish(m_feedbackLabel);
    m_feedbackLabel->style()->polish(m_feedbackLabel);
    m_feedbackLabel->setText(text);
}

void AccessPage::updateLinkState()
{
    if (!m_linkStateLabel) {
        return;
    }
    if (m_link && m_linkConnected && m_deviceOnline) {
        m_linkStateLabel->setText(QStringLiteral("门锁状态：在线"));
        m_linkStateLabel->setStyleSheet(QStringLiteral("color: #6fd07a;"));
    } else if (m_link && m_linkConnected) {
        m_linkStateLabel->setText(QStringLiteral("门锁状态：连接中…"));
        m_linkStateLabel->setStyleSheet(QStringLiteral("color: #e6c15a;"));
    } else {
        m_linkStateLabel->setText(QStringLiteral("门锁状态：离线"));
        m_linkStateLabel->setStyleSheet(QStringLiteral("color: #ff8a8a;"));
    }
}

void AccessPage::onVerify()
{
    if (m_flow.active) {
        return;
    }
    const QString empNo = m_empNoEdit->text().trimmed();
    const QString password = m_passwordEdit->text();
    if (empNo.isEmpty() || password.isEmpty()) {
        setFeedback(QStringLiteral("error"), QStringLiteral("请输入工号和密码后再核验"));
        return;
    }

    const AccessDecision decision = AccessService::verifyPerson(empNo, password);
    startFlow(decision);

    if (!decision.allowed) {
        // 核验未通过：直接给出拒绝结论，同时抓拍留证
        m_flow.verdictDone = true;
        m_flow.finalAllowed = false;
        m_flow.finalReason = decision.reason;
        setFeedback(QStringLiteral("error"), QStringLiteral("通行拒绝：%1").arg(decision.reason));
        m_camera->capture();
        maybeFinalizeFlow();
        return;
    }

    setFeedback(QStringLiteral("pending"),
                QStringLiteral("核验通过：%1\n正在请求门锁开门…").arg(decision.displayName));
    m_camera->capture();

    if (!m_link) {
        finishVerdict(false, QStringLiteral("设备未连接"));
        return;
    }
    // 跨线程调用通信对象：排队到通信线程执行
    QMetaObject::invokeMethod(m_link, [this]() {
        if (m_link) {
            m_link->sendCommand(QStringLiteral("open_door"));
        }
    }, Qt::QueuedConnection);
}

void AccessPage::onClear()
{
    if (m_flow.active) {
        return;
    }
    m_empNoEdit->clear();
    m_passwordEdit->clear();
    setFeedback(QStringLiteral("idle"), QStringLiteral("等待核验：请输入工号与密码"));
    m_empNoEdit->setFocus();
}

void AccessPage::onCapture()
{
    m_camera->capture();
}

void AccessPage::onSnapshotSaved(const QString &path)
{
    showSnapshot(path);
    m_snapshotInfo->setText(QStringLiteral("已保存：%1").arg(QFileInfo(path).fileName()));

    if (m_flow.active && !m_flow.snapshotDone) {
        m_flow.snapshotPath = path;
        m_flow.snapshotDone = true;
        maybeFinalizeFlow();
    }
}

void AccessPage::onCaptureFailed(const QString &reason)
{
    const bool wasFlowCapture = m_flow.active && !m_flow.snapshotDone;
    if (wasFlowCapture) {
        // 抓拍失败不阻塞业务记录，留证字段置空继续落库
        m_flow.snapshotDone = true;
        maybeFinalizeFlow();
    } else {
        QMessageBox::warning(this, QStringLiteral("抓拍失败"), reason);
    }
}

void AccessPage::onCommandDispatched(quint32 seq, const QString &msgType)
{
    if (m_flow.active && !m_flow.verdictDone && msgType == QLatin1String("open_door")
        && m_flow.openSeq == 0) {
        m_flow.openSeq = seq;
    }
}

void AccessPage::onCommandAcked(quint32 seq, int code, const QString &msg)
{
    if (!m_flow.active || m_flow.verdictDone) {
        return;
    }
    if (m_flow.openSeq != 0 && seq != m_flow.openSeq) {
        return;
    }
    if (code == 0) {
        finishVerdict(true, msg.isEmpty() ? QStringLiteral("门已开启") : msg);
    } else {
        finishVerdict(false, QStringLiteral("门锁返回错误码 %1：%2").arg(code).arg(msg));
    }
}

void AccessPage::onCommandFailed(quint32 seq, const QString &reason)
{
    if (!m_flow.active || m_flow.verdictDone) {
        return;
    }
    if (m_flow.openSeq != 0 && seq != m_flow.openSeq) {
        return;
    }
    finishVerdict(false, reason);
}

void AccessPage::startFlow(const AccessDecision &decision)
{
    m_flow = PendingFlow();
    m_flow.active = true;
    m_flow.decision = decision;
    m_flow.flowId = ++m_flowCounter;
    m_verifyBtn->setEnabled(false);

    // 抓拍兜底：3 秒内未收到抓拍结果则按无留证继续，避免流程卡死
    const int flowId = m_flow.flowId;
    QTimer::singleShot(3000, this, [this, flowId]() {
        if (m_flow.active && m_flow.flowId == flowId && !m_flow.snapshotDone) {
            m_flow.snapshotDone = true;
            maybeFinalizeFlow();
        }
    });
}

void AccessPage::finishVerdict(bool allowed, const QString &reason)
{
    if (!m_flow.active) {
        return;
    }
    m_flow.verdictDone = true;
    m_flow.finalAllowed = allowed;
    m_flow.finalReason = reason;

    if (allowed) {
        setFeedback(QStringLiteral("success"),
                    QStringLiteral("通行成功：%1\n%2").arg(m_flow.decision.displayName, reason));
    } else {
        setFeedback(QStringLiteral("error"),
                    QStringLiteral("放行失败：%1\n%2").arg(m_flow.decision.displayName, reason));
    }
    maybeFinalizeFlow();
}

void AccessPage::maybeFinalizeFlow()
{
    if (!m_flow.active || !m_flow.verdictDone || !m_flow.snapshotDone) {
        return;
    }
    finalizeFlow();
}

void AccessPage::finalizeFlow()
{
    const int recordId = AccessService::recordPass(
        m_flow.decision, m_flow.finalAllowed, m_flow.finalReason, m_flow.snapshotPath);
    const bool allowed = m_flow.finalAllowed;

    m_flow = PendingFlow();
    m_verifyBtn->setEnabled(true);
    m_passwordEdit->clear();
    if (allowed) {
        m_empNoEdit->clear();
        m_empNoEdit->setFocus();
    } else {
        m_passwordEdit->setFocus();
    }

    if (recordId > 0) {
        emit passRecorded();
    }
}

void AccessPage::showSnapshot(const QString &path)
{
    QPixmap pixmap(path);
    if (pixmap.isNull()) {
        m_snapshotPreview->setPixmap(QPixmap());
        m_snapshotPreview->setText(QStringLiteral("图片无法加载"));
        return;
    }
    m_snapshotPreview->setText(QString());
    m_snapshotPreview->setPixmap(pixmap.scaled(m_snapshotPreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}
