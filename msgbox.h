#ifndef MSGBOX_H
#define MSGBOX_H

#include <QWidget>

namespace Ui {
class msgbox;
}

class msgbox : public QWidget
{
    Q_OBJECT

public:
    explicit msgbox(QWidget *parent = nullptr);

    //设置不同样式
    void setstyle(const QString &title,const QString &iconfilename,const QString &msg);

    //更新msgbox页面ui文字
    void updateUI();

    //根据图标大小设置label大小
    void setsize(int x , int y);

    ~msgbox();

protected:

    //添加显示事件处理
    void showEvent(QShowEvent *event) override;

private slots:
    void on_btn_confirm_clicked();

    void on_btn_close_clicked();

signals:

    //自定义关闭信号条
    void closed();

private:
    Ui::msgbox *ui;
};

#endif // MSGBOX_H
