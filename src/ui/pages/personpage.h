#ifndef PERSONPAGE_H
#define PERSONPAGE_H

#include <QWidget>

class PersonTableModel;
struct Person;
class QTableView;
class QLineEdit;
class QLabel;
class QPushButton;

/**
 * 人员管理页：搜索、新增、编辑、停用/启用。
 */
class PersonPage : public QWidget
{
    Q_OBJECT

public:
    explicit PersonPage(QWidget *parent = nullptr);

    void refresh();

signals:
    void personChanged();

private slots:
    void onAdd();
    void onEdit();
    void onToggleStatus();
    void onSearchChanged(const QString &text);
    void updateActionState();

private:
    void setupUi();
    bool selectedPerson(Person *out) const;

    PersonTableModel *m_model = nullptr;
    QTableView *m_table = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_countLabel = nullptr;
    QPushButton *m_editBtn = nullptr;
    QPushButton *m_toggleBtn = nullptr;
};

#endif // PERSONPAGE_H
