#ifndef ADMINMENU_H
#define ADMINMENU_H

#include <QWidget>

namespace Ui {
class adminMenu;
}

class adminMenu : public QWidget
{
    Q_OBJECT

public:
    explicit adminMenu(QWidget *parent = nullptr);

    // 更新界面文本，适配当前语言
    void updateUI();

    // 设置背景图片
    void setbackground(const QString &filename);

    ~adminMenu();

private slots:

    // 返回按钮点击：关闭当前界面，返回主窗口
    void on_returnBtn_clicked();

    // 跳转到报表页面
    void on_reportBtn_clicked();

    // 跳转到邮箱设置页面
    void on_emailsettingBtn_clicked();

    // 跳转到管理员柜子管理页面
    void on_adminlockerBtn_clicked();

    //跳转到柜子价格设置界面
    void on_pricesetting_clicked();

    //跳转到图表报表界面
    void on_statementsBtn_clicked();

private:
    Ui::adminMenu *ui;
};

#endif // ADMINMENU_H
