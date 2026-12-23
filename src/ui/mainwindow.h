#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QStringList>

class QStackedWidget;
class QPushButton;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void setupUi();
    QWidget *createSidebar();
    QPushButton *createNavButton(const QString &text, int pageIndex);
    void switchPage(int pageIndex);

    QStackedWidget *m_stack = nullptr;
    QList<QPushButton *> m_navButtons;
    QStringList m_pageNames;
};

#endif // MAINWINDOW_H
