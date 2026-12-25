#ifndef PERSONDIALOG_H
#define PERSONDIALOG_H

#include "data/dao/persondao.h"

#include <QDialog>

class QLineEdit;
class QComboBox;
class QLabel;

/**
 * 人员新增 / 编辑对话框：负责表单展示与输入校验。
 */
class PersonDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PersonDialog(QWidget *parent = nullptr);

    // 编辑模式：填入已有人员信息
    void setPerson(const Person &person);

    // 读取表单结果
    Person person() const;
    QString password() const;

private slots:
    void onBrowsePhoto();
    void onConfirm();

private:
    void setupUi();
    bool validate(QString *error) const;
    void updatePhotoPreview();

    int m_personId = 0;
    QLineEdit *m_empNoEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_deptEdit = nullptr;
    QComboBox *m_roleCombo = nullptr;
    QLineEdit *m_pwdEdit = nullptr;
    QLineEdit *m_pwdConfirmEdit = nullptr;
    QLineEdit *m_photoEdit = nullptr;
    QLabel *m_photoPreview = nullptr;
};

#endif // PERSONDIALOG_H
