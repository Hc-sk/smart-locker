#ifndef REPORT_H
#define REPORT_H

#include <QWidget>
#include <languagemanager.h>

namespace Ui {
class report;
}

class report : public QWidget
{
    Q_OBJECT

public:
    explicit report(QWidget *parent = nullptr);

    //显示日志表格
    void showOperationLog();

    //更新UI界面
    void updateUI();

    //设置背景
    void setbackground(const QString & filename);

    ~report();

private slots:

    //返回按钮事件
    void on_returnBtn_clicked();

    //删除日志操作
    void onDeleteButtonClicked();

private:
    Ui::report *ui;
};

#endif // REPORT_H
