#ifndef RETRIEVEVIEW_H
#define RETRIEVEVIEW_H
#include <QWidget>
#include <languagemanager.h>
#include <QSignalMapper>
#include <QPushButton>

namespace Ui {
class retrieveView;
}

class retrieveView : public QWidget
{
    Q_OBJECT

public:
    explicit retrieveView(QWidget *parent = nullptr);

    //更新retrieveview页面的ui文字
    void updateUI();

    //初始化颜色按钮
    void initcolorBtn(QPushButton *btn,QString color);

    //将所选可行的颜色按钮设置为选中状态
    void setColorSelected(int colorID);

    //清除选中状态
    void clearColorSelection();

    //设置背景
    void setbackground(const QString & filename);

    //展示颜色按钮
    void showColorBtn();

    ~retrieveView();

private slots:

    void on_returnBtn_clicked();

    //实现结束存取操作
    void on_fininshBtn_clicked();

    //实现颜色按钮点击处理函数
    void onLockerButtonClicked(int colorID);

    //实现继续存取操作
    void on_continueBtn_clicked();

private:
    Ui::retrieveView *ui;

    //用于映射按钮到颜色
    QSignalMapper *m_signalMapper;

    //声明颜色列表
    static const QStringList m_colorlist;

    //当前选中的柜子id
    int m_selectedColorID = -1;

    //设置stackWidget显示当前索引号
    int currentPage = 1;

signals:

    //返回值信号
    void Mysignal();

};
#endif
