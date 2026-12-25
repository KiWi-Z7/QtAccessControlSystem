#include "camerawidget.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

CameraWidget::CameraWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

CameraWidget::~CameraWidget()
{
    stop();
}

void CameraWidget::setupUi()
{
    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    // 预览区
    m_previewStack = new QStackedWidget(this);
    m_previewStack->setObjectName(QStringLiteral("cameraPreview"));
    m_previewStack->setMinimumSize(480, 320);

    m_imageLabel = new QLabel(m_previewStack);
    m_imageLabel->setObjectName(QStringLiteral("cameraImage"));
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    m_previewStack->addWidget(m_imageLabel);

    root->addWidget(m_previewStack, 1);

    // 底部状态栏
    QHBoxLayout *footer = new QHBoxLayout;
    footer->setSpacing(8);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName(QStringLiteral("cameraStatus"));
    footer->addWidget(m_statusLabel, 1);

    m_browseImageBtn = new QPushButton(QStringLiteral("本地图片…"), this);
    connect(m_browseImageBtn, &QPushButton::clicked, this, &CameraWidget::onBrowseImage);
    footer->addWidget(m_browseImageBtn);

    m_browseVideoBtn = new QPushButton(QStringLiteral("本地视频…"), this);
    connect(m_browseVideoBtn, &QPushButton::clicked, this, &CameraWidget::onBrowseVideo);
    footer->addWidget(m_browseVideoBtn);

    root->addLayout(footer);
}

CameraWidget::Mode CameraWidget::mode() const
{
    return m_mode;
}

bool CameraWidget::isRealCamera() const
{
    return m_mode == ModeCamera;
}

QString CameraWidget::sourceDescription() const
{
    return m_sourceDescription;
}

QString CameraWidget::lastError() const
{
    return m_lastError;
}

void CameraWidget::start()
{
    startCamera();
}

void CameraWidget::stop()
{
}

void CameraWidget::startCamera()
{
    // 真实摄像头接入在后续提交中实现，此处先走降级
    enterFallback(QStringLiteral("未检测到可用摄像头"));
}

void CameraWidget::enterFallback(const QString &reason)
{
    m_lastError = reason;
    const QPixmap placeholder = generatePlaceholderPixmap();
    switchToImageMode(placeholder, QStringLiteral("本地图片模拟源（未检测到摄像头）"));
}

void CameraWidget::switchToImageMode(const QPixmap &pixmap, const QString &description)
{
    m_mode = ModeImage;
    m_sourcePixmap = pixmap;
    m_sourceDescription = description;
    m_previewStack->setCurrentWidget(m_imageLabel);
    updateFallbackPixmap();
    updateStatus();
    updateFallbackButtons();
    emit modeChanged(m_mode);
}

void CameraWidget::switchToVideoMode(const QString &filePath)
{
    Q_UNUSED(filePath);
    // 本地视频播放将在后续提交中实现
}

void CameraWidget::updateFallbackPixmap()
{
    if (m_sourcePixmap.isNull()) {
        m_imageLabel->setPixmap(QPixmap());
        return;
    }
    const QSize target = m_imageLabel->size();
    if (target.isEmpty()) {
        m_imageLabel->setPixmap(m_sourcePixmap);
        return;
    }
    m_imageLabel->setPixmap(m_sourcePixmap.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void CameraWidget::updateStatus()
{
    m_statusLabel->setText(QStringLiteral("预览源：%1").arg(m_sourceDescription));
}

void CameraWidget::updateFallbackButtons()
{
    const bool fallback = (m_mode != ModeCamera);
    m_browseImageBtn->setVisible(fallback);
    m_browseVideoBtn->setVisible(fallback);
}

void CameraWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (m_mode == ModeImage) {
        updateFallbackPixmap();
    }
}

void CameraWidget::capture()
{
    if (m_mode == ModeImage) {
        if (m_sourcePixmap.isNull()) {
            emit captureFailed(QStringLiteral("当前没有可抓拍的画面"));
            return;
        }
        const QString path = nextSnapshotPath();
        if (!m_sourcePixmap.save(path, "PNG")) {
            emit captureFailed(QStringLiteral("抓拍图片保存失败：%1").arg(path));
            return;
        }
        emit snapshotSaved(path);
        return;
    }
    emit captureFailed(QStringLiteral("当前没有可用的视频源"));
}

void CameraWidget::setFallbackImage(const QString &filePath)
{
    QPixmap pixmap(filePath);
    if (pixmap.isNull()) {
        m_lastError = QStringLiteral("无法加载图片：%1").arg(filePath);
        emit captureFailed(m_lastError);
        return;
    }
    m_sourceImagePath = filePath;
    switchToImageMode(pixmap, QStringLiteral("本地图片：%1").arg(QFileInfo(filePath).fileName()));
}

void CameraWidget::setFallbackVideo(const QString &filePath)
{
    switchToVideoMode(filePath);
}

void CameraWidget::onBrowseImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择本地图片"),
        QString(),
        QStringLiteral("图片文件 (*.png *.jpg *.jpeg *.bmp)"));
    if (!path.isEmpty()) {
        setFallbackImage(path);
    }
}

void CameraWidget::onBrowseVideo()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择本地视频"),
        QString(),
        QStringLiteral("视频文件 (*.mp4 *.avi *.mov *.mkv)"));
    if (!path.isEmpty()) {
        setFallbackVideo(path);
    }
}

QPixmap CameraWidget::generatePlaceholderPixmap() const
{
    const int w = 640;
    const int h = 480;
    QPixmap pm(w, h);
    QPainter painter(&pm);
    painter.setRenderHint(QPainter::Antialiasing, true);

    // 深色渐变背景
    QLinearGradient gradient(0, 0, 0, h);
    gradient.setColorAt(0.0, QColor(0x22, 0x2a, 0x35));
    gradient.setColorAt(1.0, QColor(0x11, 0x15, 0x1a));
    painter.fillRect(pm.rect(), gradient);

    // 网格线，模拟监控画面质感
    painter.setPen(QPen(QColor(255, 255, 255, 14), 1));
    for (int x = 40; x < w; x += 40) {
        painter.drawLine(x, 0, x, h);
    }
    for (int y = 40; y < h; y += 40) {
        painter.drawLine(0, y, w, y);
    }

    // 四角取景框
    painter.setPen(QPen(QColor(0x4c, 0x9a, 0xff), 2));
    const int m = 24;
    const int len = 34;
    painter.drawLine(m, m, m + len, m);
    painter.drawLine(m, m, m, m + len);
    painter.drawLine(w - m, m, w - m - len, m);
    painter.drawLine(w - m, m, w - m, m + len);
    painter.drawLine(m, h - m, m + len, h - m);
    painter.drawLine(m, h - m, m, h - m - len);
    painter.drawLine(w - m, h - m, w - m - len, h - m);
    painter.drawLine(w - m, h - m, w - m, h - m - len);

    // 中央提示文字
    QFont titleFont = painter.font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(QColor(0xe6, 0xed, 0xf5));
    painter.drawText(QRect(0, h / 2 - 44, w, 36), Qt::AlignCenter, QStringLiteral("本地图片模拟源"));

    QFont subFont = painter.font();
    subFont.setPointSize(10);
    subFont.setBold(false);
    painter.setFont(subFont);
    painter.setPen(QColor(0x8b, 0x95, 0xa3));
    painter.drawText(QRect(0, h / 2 - 4, w, 28), Qt::AlignCenter,
                     QStringLiteral("未检测到可用摄像头，已自动降级"));

    // 左上角 REC 标记与时间
    painter.setPen(QColor(0xe0, 0x6c, 0x6c));
    painter.drawText(QRect(m + 10, m + 6, 200, 20), Qt::AlignLeft | Qt::AlignVCenter,
                     QStringLiteral("● 模拟预览"));
    painter.setPen(QColor(0x8b, 0x95, 0xa3));
    painter.drawText(QRect(w - m - 210, m + 6, 200, 20), Qt::AlignRight | Qt::AlignVCenter,
                     QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));

    return pm;
}

QString CameraWidget::nextSnapshotPath() const
{
    const QString dirPath = QCoreApplication::applicationDirPath() + QStringLiteral("/data/snapshots");
    QDir().mkpath(dirPath);
    const QString fileName = QStringLiteral("snap_%1.png")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss_zzz")));
    return dirPath + QStringLiteral("/") + fileName;
}
