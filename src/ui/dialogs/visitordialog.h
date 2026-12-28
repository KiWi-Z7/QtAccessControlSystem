#ifndef VISITORDIALOG_H
#define VISITORDIALOG_H

#include "data/dao/visitordao.h"

#include <QDialog>

class QLineEdit;
class QDateTimeEdit;

/**
 * 访客预约登记对话框：姓名、手机号、被访人、预约有效期。
 */
class VisitorDialog : public QDialog
{
    Q_OBJECT

public:
    explicit VisitorDialog(QWidget *parent = nullptr);

    Visitor visitor() const;

private slots:
    void onConfirm();

private:
    void setupUi();
    bool validate(QString *error) const;

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_phoneEdit = nullptr;
    QLineEdit *m_hostEdit = nullptr;
    QDateTimeEdit *m_fromEdit = nullptr;
    QDateTimeEdit *m_toEdit = nullptr;
};

#endif // VISITORDIALOG_H
