#ifndef ADMINLOCKER_H
#define ADMINLOCKER_H

#include <QWidget>
#include <QSignalMapper>

namespace Ui {
class adminlocker;
}

class adminlocker : public QWidget
{
    Q_OBJECT

public:
    explicit adminlocker(QWidget *parent = nullptr);

    //更新admnlocker页面ui文字
    void updateUI();

    //更新柜子状态ui
    void updateLockerDisplay();

    //将所选可行的柜子按钮设置为选中状态
    void setLockerSelected(int lockerID);

    //清除当前选中的柜子样式
    void clearLockerSelection();

    //设置adminlocker界面背景
    void setbackground(const QString &filename);

    ~adminlocker();

private slots:

    // 返回按钮点击：关闭当前界面，返回管理员菜单
    void on_returnBtn_clicked();

    // 清空所有柜子数据
    void on_clearBtn_clicked();

    // 显示或隐藏柜子存放时间
    void on_showtimeBtn_clicked();

    // 柜子按钮点击处理
    void onLockerButtonClicked(int lockerID);

    // 显示或隐藏所选柜子详情
    void on_detailBtn_clicked();

    // 发送所选柜子用户取件邮件
    void on_sendEmailBtn_clicked();

private:
    Ui::adminlocker *ui;

    // 是否正在显示柜子存放时间
    bool m_showingTimes = false;

    // 当前选中的柜子ID，-1表示无选中
    int m_selectedLockerID = -1;

    //用于映射按钮到ID
    QSignalMapper *m_signalMapper;

};

#endif // ADMINLOCKER_H
