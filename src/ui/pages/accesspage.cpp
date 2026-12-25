#include "accesspage.h"

#include "ui/widgets/camerawidget.h"

#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVariant>

AccessPage::AccessPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    m_camera->start();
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

    QPushButton *captureBtn = new QPushButton(QStringLiteral("抓拍留证"), this);
    captureBtn->setProperty("accent", true);
    captureBtn->setFixedHeight(36);
    connect(captureBtn, &QPushButton::clicked, this, &AccessPage::onCapture);
    captureRow->addWidget(captureBtn);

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

    // 右侧：核验区占位
    QFrame *verifyCard = new QFrame(this);
    verifyCard->setObjectName(QStringLiteral("card"));
    QVBoxLayout *verifyLayout = new QVBoxLayout(verifyCard);
    verifyLayout->setContentsMargins(20, 20, 20, 20);
    verifyLayout->setSpacing(10);

    QLabel *verifyTitle = new QLabel(QStringLiteral("身份核验"), verifyCard);
    verifyTitle->setObjectName(QStringLiteral("cardTitle"));
    verifyLayout->addWidget(verifyTitle);

    QLabel *verifyHint = new QLabel(QStringLiteral("工号 + 密码核验、访客临时码与放行反馈将在后续阶段接入。"), verifyCard);
    verifyHint->setObjectName(QStringLiteral("pageHint"));
    verifyHint->setWordWrap(true);
    verifyLayout->addWidget(verifyHint);
    verifyLayout->addStretch();

    mainLayout->addWidget(verifyCard, 2);
    layout->addLayout(mainLayout, 1);
}

void AccessPage::onCapture()
{
    m_camera->capture();
}

void AccessPage::onSnapshotSaved(const QString &path)
{
    showSnapshot(path);
    m_snapshotInfo->setText(QStringLiteral("已保存：%1").arg(QFileInfo(path).fileName()));
}

void AccessPage::onCaptureFailed(const QString &reason)
{
    QMessageBox::warning(this, QStringLiteral("抓拍失败"), reason);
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
