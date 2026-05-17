#ifndef EXTRAPAY_H
#define EXTRAPAY_H

#include <QWidget>
#include <languagemanager.h>

namespace Ui {
class extrapay;
}

class extrapay : public QWidget
{
    Q_OBJECT

public:
    explicit extrapay(QWidget *parent = nullptr);

    //设置应超时金额与locker_id
    void setmoneyid(double extramoney,int lockerID);

    //展示超时金额
    void showmoney();

    //设置exteapay界面的背景
    void setbackground(const QString & filename);

    ~extrapay();

private slots:

    //确认按钮事件
    void on_confirmBtn_clicked();

    //更新extrapay页面的ui文字
    void updateUI();

private:
    Ui::extrapay *ui;

    //声明超时应付金额
    double m_money;

    //声明超时柜子
    int m_lockerID;
};

#endif
