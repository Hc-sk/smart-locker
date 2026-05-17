#ifndef PAYVIEW_H
#define PAYVIEW_H

#include <QWidget>
#include <languagemanager.h>


namespace Ui {
class payView;
}

class payView : public QWidget
{
    Q_OBJECT

public:
    explicit payView(QWidget *parent = nullptr);

    //更新PayView的ui文字
    void updateUI();

    //设置柜子id
    void setLockeID(int lockerID);

    //设置柜子密码
    void setLockerPassword(QString password);

    //设置柜子主人邮箱
    void setLockerIdAddress(QString address);

    //展示柜子费用
    void showpaymoney();

    //设置背景
    void setbackground(const QString & filename);

    ~payView();

private:
    Ui::payView *ui;

    //存储柜子ID
    int m_lockerID;

    //存储柜子密码
    QString m_password;

    //柜子主任邮箱
    QString m_address;


signals:

    //发出返回信号
    void Mysginal();

    //发出返回主页的信号
    void ReturnToMain();

private slots:

    //返回按钮事件
    void on_returnBtn_clicked();

    //确认按钮事件
    void on_confirmBtn_clicked();
};

#endif // PAYVIEW_H
