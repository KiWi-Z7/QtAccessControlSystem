#ifndef ACCESSPAGE_H
#define ACCESSPAGE_H

#include "core/accessservice.h"

#include <QWidget>

class CameraWidget;
class DeviceLink;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;

/**
 * 门禁通行页：左侧摄像头预览与抓拍留证，右侧支持两种核验方式：
 *   员工通行：工号 + 密码
 *   访客通行：临时授权码
 * 核验通过后向虚拟门锁发送 open_door 并等待 ACK，最终结果写入通行记录。
 */
class AccessPage : public QWidget
{
    Q_OBJECT

public:
    explicit AccessPage(QWidget *parent = nullptr);

    // 注入通信客户端（对象位于工作线程，调用其槽会自动排队）
    void setDeviceLink(DeviceLink *link);

signals:
    void passRecorded();

private slots:
    void onVerify();
    void onClear();
    void onCapture();
    void onModeChanged(int index);
    void onSnapshotSaved(const QString &path);
    void onCaptureFailed(const QString &reason);
    void onCommandDispatched(quint32 seq, const QString &msgType);
    void onCommandAcked(quint32 seq, int code, const QString &msg);
    void onCommandFailed(quint32 seq, const QString &reason);

private:
    struct PendingFlow
    {
        bool active = false;
        int flowId = 0;
        AccessDecision decision;
        bool verdictDone = false;
        bool snapshotDone = false;
        bool finalAllowed = false;
        QString finalReason;
        QString snapshotPath;
        quint32 openSeq = 0;
    };

    void setupUi();
    QWidget *createVerifyCard();
    QWidget *createPersonForm();
    QWidget *createVisitorForm();
    void showSnapshot(const QString &path);
    void setFeedback(const QString &state, const QString &text);
    void updateLinkState();
    void startFlow(const AccessDecision &decision);
    void finishVerdict(bool allowed, const QString &reason);
    void maybeFinalizeFlow();
    void finalizeFlow();
    QString idleFeedbackText() const;

    CameraWidget *m_camera = nullptr;
    DeviceLink *m_link = nullptr;
    QLabel *m_snapshotPreview = nullptr;
    QLabel *m_snapshotInfo = nullptr;
    QLabel *m_linkStateLabel = nullptr;
    QLabel *m_feedbackLabel = nullptr;
    QComboBox *m_modeCombo = nullptr;
    QStackedWidget *m_formStack = nullptr;
    QLineEdit *m_empNoEdit = nullptr;
    QLineEdit *m_passwordEdit = nullptr;
    QLineEdit *m_visitorCodeEdit = nullptr;
    QPushButton *m_verifyBtn = nullptr;
    QPushButton *m_captureBtn = nullptr;

    PendingFlow m_flow;
    int m_flowCounter = 0;
    bool m_linkConnected = false;
    bool m_deviceOnline = false;
};

#endif // ACCESSPAGE_H
