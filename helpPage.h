#ifndef HELPPAGE_H
#define HELPPAGE_H

#include <QWidget>

namespace Ui {
class helpPage;
}

class helpPage : public QWidget
{
    Q_OBJECT

public:

    explicit helpPage(QWidget *parent = nullptr);

    //更新页面ui翻译
    void updateUI();

    //设置背景
    void setbackground(const QString & filename);

    ~helpPage();

private slots:

    //打开欢迎使用界面
    void on_welcomeBtn_clicked();

    //打开用户指导界面
    void on_useguideBtn_clicked();

    //打开相关问题界面
    void on_problemBtn_clicked();

    //打开联系方式界面
    void on_callBtn_clicked();

    //返回主界面
    void on_returnBtn_clicked();

signals:

    //自定义返回信号
    void MySignal();

private:

    Ui::helpPage *ui;

    //设置当前stackwidget显示页面的index
    int currentPage = 0;
};

#endif // HELPPAGE_H
