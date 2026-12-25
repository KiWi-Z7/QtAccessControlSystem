#ifndef ACCESSPAGE_H
#define ACCESSPAGE_H

#include <QWidget>

class CameraWidget;
class QLabel;

/**
 * 门禁通行页：左侧摄像头预览与抓拍留证，右侧核验区（后续完善）。
 */
class AccessPage : public QWidget
{
    Q_OBJECT

public:
    explicit AccessPage(QWidget *parent = nullptr);

private slots:
    void onCapture();
    void onSnapshotSaved(const QString &path);
    void onCaptureFailed(const QString &reason);

private:
    void setupUi();
    void showSnapshot(const QString &path);

    CameraWidget *m_camera = nullptr;
    QLabel *m_snapshotPreview = nullptr;
    QLabel *m_snapshotInfo = nullptr;
};

#endif // ACCESSPAGE_H
