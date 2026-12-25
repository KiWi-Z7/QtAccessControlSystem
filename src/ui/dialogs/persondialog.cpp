#include "persondialog.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

PersonDialog::PersonDialog(QWidget *parent)
    : QDialog(parent)
{
    setupUi();
}

void PersonDialog::setupUi()
{
    setWindowTitle(QStringLiteral("新增人员"));
    setModal(true);
    setMinimumWidth(460);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 20, 24, 20);
    root->setSpacing(14);

    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(12);

    m_empNoEdit = new QLineEdit(this);
    m_empNoEdit->setPlaceholderText(QStringLiteral("例如 E1001"));
    form->addRow(QStringLiteral("工号 *"), m_empNoEdit);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText(QStringLiteral("请输入姓名"));
    form->addRow(QStringLiteral("姓名 *"), m_nameEdit);

    m_deptEdit = new QLineEdit(this);
    m_deptEdit->setPlaceholderText(QStringLiteral("例如 技术部"));
    form->addRow(QStringLiteral("部门"), m_deptEdit);

    m_roleCombo = new QComboBox(this);
    m_roleCombo->addItems({QStringLiteral("员工"), QStringLiteral("管理员"), QStringLiteral("安保")});
    form->addRow(QStringLiteral("角色"), m_roleCombo);

    m_pwdEdit = new QLineEdit(this);
    m_pwdEdit->setEchoMode(QLineEdit::Password);
    m_pwdEdit->setPlaceholderText(QStringLiteral("至少 4 位"));
    form->addRow(QStringLiteral("密码 *"), m_pwdEdit);

    m_pwdConfirmEdit = new QLineEdit(this);
    m_pwdConfirmEdit->setEchoMode(QLineEdit::Password);
    m_pwdConfirmEdit->setPlaceholderText(QStringLiteral("再次输入密码"));
    form->addRow(QStringLiteral("确认密码 *"), m_pwdConfirmEdit);

    QWidget *photoRow = new QWidget(this);
    QHBoxLayout *photoLayout = new QHBoxLayout(photoRow);
    photoLayout->setContentsMargins(0, 0, 0, 0);
    photoLayout->setSpacing(8);
    m_photoEdit = new QLineEdit(photoRow);
    m_photoEdit->setPlaceholderText(QStringLiteral("可选，用于登记留档"));
    QPushButton *browseBtn = new QPushButton(QStringLiteral("浏览…"), photoRow);
    connect(browseBtn, &QPushButton::clicked, this, &PersonDialog::onBrowsePhoto);
    connect(m_photoEdit, &QLineEdit::textChanged, this, &PersonDialog::updatePhotoPreview);
    photoLayout->addWidget(m_photoEdit, 1);
    photoLayout->addWidget(browseBtn);
    form->addRow(QStringLiteral("照片"), photoRow);

    root->addLayout(form);

    m_photoPreview = new QLabel(this);
    m_photoPreview->setObjectName(QStringLiteral("photoPreview"));
    m_photoPreview->setFixedSize(110, 110);
    m_photoPreview->setAlignment(Qt::AlignCenter);
    m_photoPreview->setText(QStringLiteral("未选择照片"));
    QHBoxLayout *previewRow = new QHBoxLayout;
    previewRow->addStretch();
    previewRow->addWidget(m_photoPreview);
    previewRow->addStretch();
    root->addLayout(previewRow);

    QHBoxLayout *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    QPushButton *cancelBtn = new QPushButton(QStringLiteral("取消"), this);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    QPushButton *saveBtn = new QPushButton(QStringLiteral("保存"), this);
    saveBtn->setProperty("accent", true);
    saveBtn->setDefault(true);
    connect(saveBtn, &QPushButton::clicked, this, &PersonDialog::onConfirm);
    btnRow->addWidget(cancelBtn);
    btnRow->addWidget(saveBtn);
    root->addLayout(btnRow);
}

void PersonDialog::setPerson(const Person &person)
{
    m_personId = person.id;
    setWindowTitle(QStringLiteral("编辑人员"));
    m_empNoEdit->setText(person.empNo);
    m_nameEdit->setText(person.name);
    m_deptEdit->setText(person.dept);
    int roleIndex = m_roleCombo->findText(person.role);
    if (roleIndex < 0 && !person.role.isEmpty()) {
        m_roleCombo->addItem(person.role);
        roleIndex = m_roleCombo->findText(person.role);
    }
    if (roleIndex >= 0) {
        m_roleCombo->setCurrentIndex(roleIndex);
    }
    m_pwdEdit->setPlaceholderText(QStringLiteral("留空表示不修改密码"));
    m_pwdConfirmEdit->setPlaceholderText(QStringLiteral("修改密码时再次输入"));
    m_photoEdit->setText(person.photoPath);
    updatePhotoPreview();
}

Person PersonDialog::person() const
{
    Person p;
    p.id = m_personId;
    p.empNo = m_empNoEdit->text().trimmed();
    p.name = m_nameEdit->text().trimmed();
    p.dept = m_deptEdit->text().trimmed();
    p.role = m_roleCombo->currentText();
    p.photoPath = m_photoEdit->text().trimmed();
    return p;
}

QString PersonDialog::password() const
{
    return m_pwdEdit->text();
}

void PersonDialog::onBrowsePhoto()
{
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("选择照片"),
        QString(),
        QStringLiteral("图片文件 (*.png *.jpg *.jpeg *.bmp)"));
    if (!path.isEmpty()) {
        m_photoEdit->setText(path);
    }
}

void PersonDialog::onConfirm()
{
    QString error;
    if (!validate(&error)) {
        QMessageBox::warning(this, QStringLiteral("输入有误"), error);
        return;
    }
    accept();
}

bool PersonDialog::validate(QString *error) const
{
    const QString empNo = m_empNoEdit->text().trimmed();
    const QString name = m_nameEdit->text().trimmed();
    const QString pwd = m_pwdEdit->text();
    const QString pwdConfirm = m_pwdConfirmEdit->text();

    if (empNo.isEmpty()) {
        *error = QStringLiteral("工号不能为空。");
        return false;
    }
    if (name.isEmpty()) {
        *error = QStringLiteral("姓名不能为空。");
        return false;
    }
    if (m_personId == 0 && pwd.isEmpty()) {
        *error = QStringLiteral("新增人员必须设置密码。");
        return false;
    }
    if (!pwd.isEmpty() && pwd.size() < 4) {
        *error = QStringLiteral("密码长度至少 4 位。");
        return false;
    }
    if (pwd != pwdConfirm) {
        *error = QStringLiteral("两次输入的密码不一致。");
        return false;
    }
    return true;
}

void PersonDialog::updatePhotoPreview()
{
    const QString path = m_photoEdit->text().trimmed();
    QPixmap pixmap(path);
    if (pixmap.isNull()) {
        m_photoPreview->setPixmap(QPixmap());
        m_photoPreview->setText(path.isEmpty() ? QStringLiteral("未选择照片") : QStringLiteral("图片无法加载"));
        return;
    }
    m_photoPreview->setText(QString());
    m_photoPreview->setPixmap(pixmap.scaled(m_photoPreview->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}
