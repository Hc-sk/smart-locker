#ifndef ADMIN_H
#define ADMIN_H

#include <QWidget>
#include <languagemanager.h>

namespace Ui {
class admin;
}

class admin : public QWidget
{
    Q_OBJECT

public:
    explicit admin(QWidget *parent = nullptr);

    //设置admin界面背景
    void setbackground(const QString &filename);

    //更新admin界面ui文字
    void updateUI();

    ~admin();

private slots:

    // 确认按钮点击：验证管理员密码
    void on_confirmBtn_clicked();

    // 返回按钮点击：关闭当前界面，返回主窗口
    void on_returnBtn_clicked();

signals:

    //定义返回主界面信号
    void MySignal();

private:
    Ui::admin *ui;
};

#endif // ADMIN_H
