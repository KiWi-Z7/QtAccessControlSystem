#ifndef CAMERAWIDGET_H
#define CAMERAWIDGET_H

#include <QPixmap>
#include <QWidget>

class QLabel;
class QPushButton;
class QStackedWidget;

/**
 * 摄像头预览与抓拍组件。
 * 有可用摄像头时显示实时画面；否则自动降级为本地图片 / 视频模拟源，
 * 抓拍统一保存到 data/snapshots/ 并发出 snapshotSaved 信号。
 */
class CameraWidget : public QWidget
{
    Q_OBJECT

public:
    enum Mode {
        ModeCamera = 0,     // 实时摄像头
        ModeImage,          // 本地图片降级
        ModeVideo,          // 本地视频降级
        ModeUnavailable     // 无任何可用视频源
    };

    explicit CameraWidget(QWidget *parent = nullptr);
    ~CameraWidget() override;

    Mode mode() const;
    bool isRealCamera() const;
    QString sourceDescription() const;
    QString lastError() const;

    // 启动预览：优先尝试真实摄像头，失败则降级
    void start();
    void stop();

public slots:
    // 抓拍一帧并保存为图片，成功发 snapshotSaved，失败发 captureFailed
    void capture();
    void setFallbackImage(const QString &filePath);
    void setFallbackVideo(const QString &filePath);

signals:
    void snapshotSaved(const QString &path);
    void captureFailed(const QString &reason);
    void modeChanged(int mode);

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onBrowseImage();
    void onBrowseVideo();

private:
    void setupUi();
    void startCamera();
    void enterFallback(const QString &reason);
    void switchToImageMode(const QPixmap &pixmap, const QString &description);
    void switchToVideoMode(const QString &filePath);
    void updateFallbackPixmap();
    void updateStatus();
    void updateFallbackButtons();
    QPixmap generatePlaceholderPixmap() const;
    QString nextSnapshotPath() const;

    QStackedWidget *m_previewStack = nullptr;
    QLabel *m_imageLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_browseImageBtn = nullptr;
    QPushButton *m_browseVideoBtn = nullptr;

    Mode m_mode = ModeUnavailable;
    QString m_sourceDescription;
    QString m_lastError;

    QPixmap m_sourcePixmap;   // 降级图片模式下的原始帧
    QString m_sourceImagePath;
    QString m_sourceVideoPath;
};

#endif // CAMERAWIDGET_H
