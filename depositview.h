#ifndef DEPOSITVIEW_H
#define DEPOSITVIEW_H

#include <QWidget>
#include <languagemanager.h>
#include "scrollimagewidget.h"
#include <QSignalMapper>
#include <agreementdialog.h>
#include <passwordinput.h>
#include <QMediaPlayer>
#include <QVideoWidget>


namespace Ui {
class depositView;
}

class depositView : public QWidget
{
    Q_OBJECT

public:
    explicit depositView(QWidget *parent = nullptr);

    //切换语言更新
    void updateUI();

    //更新柜子状态ui
    void updateLockerDisplay();

    //将所选可行的柜子按钮设置为选中状态
    void setLockerSelected(int lockerID);

    //清除选中状态
    void clearLockerSelection();

    //弹出用户协议窗口
    void showAgreement();

    //转到输入密码界面
    void showpasswordPage();

    //处理passwordView页面的槽函数
    void dealpasswordView();

    //设置depositview页面的背景
    void setbackground(const QString & filename);

    ~depositView();

private slots:

    //返回按钮事件
    void on_returnBtn_clicked();

    //实现柜子按钮点击处理函数
    void onLockerButtonClicked(int lockerID);

    //确认按钮事件
    void on_confirmBtn_clicked();

private:
    Ui::depositView *ui;

    //构建轮播图对象
    ScrollImageWidget *m_imageWidget;

    //用于映射按钮到ID
    QSignalMapper *m_signalMapper;

    //当前选中的柜子id
    int m_selectedLockerID = -1;

    //声明输入密码界面
    passwordInput *passwordPage;


signals:
    //返回值信号
    void Mysignal();
};

#endif // DEPOSITVIEW_H
