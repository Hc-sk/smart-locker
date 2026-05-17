#ifndef PASSWORDINPUT_H
#define PASSWORDINPUT_H

#include <QWidget>
#include <languagemanager.h>
#include <QSignalMapper>
#include <QPushButton>
#include <payview.h>
#include <QLineEdit>



namespace Ui {
class passwordInput;
}

class passwordInput : public QWidget
{
    Q_OBJECT

public:
    explicit passwordInput(QWidget *parent = nullptr);

    //更新passwordinput页面的ui文字
    void updateUI();

    //设置柜子Id
    void setLockerID(int lockerID);

    //初始化颜色按钮
    void initcolorBtn(QPushButton *btn,QString color);

    //展示颜色按钮
    void showColorBtn();

    //将所选可行的颜色按钮设置为选中状态
    void setColorSelected(int colorID);

    //清除选中状态
    void clearColorSelection();

    //设置背景
    void setbackground(const QString & filename);

    ~passwordInput();

private slots:

    //返回按钮事件
    void on_returnBtn_clicked();

    //点击生日+颜色选项
    void on_birthcolour_clicked();

    //点击手机号+颜色选项
    void on_numbercolour_clicked();

    void on_confirmBtn_clicked();

    //实现颜色按钮点击处理函数
    void onLockerButtonClicked(int colorID);

    //处理payView的返回信号
    void dealpayView();

    //解决光标问题
    void handleInputAndRestoreFocus(QString textToAdd);

    //解决确定按钮使能
    void handleConfirmBtn();

private:
    Ui::passwordInput *ui;

    //声明当前stackWiget显示的页面索引号
    int currentPage = 0;

    //存储柜子ID
    int my_lockerID = -1;

    //用于映射按钮到颜色
    QSignalMapper *m_signalMapper;

    //当前选中的柜子id
    int m_selectedColorID = -1;

    //声明颜色列表
    static const QStringList m_colorlist;

    //声明付款页面
    payView *payPage = nullptr;

    //声明当前stackWiget_2显示的页面索引号
    int currentPage_1 = 1;

    //声明邮箱格式是否正确
    bool isEmail = false;

    //声明输入是否正确完整
    bool isInput = false;


signals:
    void Mysignal();  //返回值信号
};

#endif // PASSWORDINPUT_H
