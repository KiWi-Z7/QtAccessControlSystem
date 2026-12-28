#ifndef VISITORPAGE_H
#define VISITORPAGE_H

#include <QWidget>

class VisitorTableModel;
struct Visitor;
class QTableView;
class QLineEdit;
class QLabel;
class QPushButton;
class QTimer;

/**
 * 访客预约页：访客登记、审核通过/拒绝、临时授权码显示与过期自动失效。
 */
class VisitorPage : public QWidget
{
    Q_OBJECT

public:
    explicit VisitorPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void visitorChanged();

private slots:
    void onAdd();
    void onApprove();
    void onReject();
    void onSearchChanged(const QString &text);
    void onExpireTick();
    void updateActionState();

private:
    void setupUi();
    bool selectedVisitor(Visitor *out) const;
    void selectVisitorById(int id);

    VisitorTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_countLabel = nullptr;
    QPushButton *m_approveBtn = nullptr;
    QPushButton *m_rejectBtn = nullptr;
    QTimer *m_expireTimer = nullptr;
};

#endif // VISITORPAGE_H
