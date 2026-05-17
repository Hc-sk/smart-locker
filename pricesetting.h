#ifndef PRICESETTING_H
#define PRICESETTING_H

#include <QWidget>
#include <QSettings>

namespace Ui {
class pricesetting;
}

class pricesetting : public QWidget
{
    Q_OBJECT

public:
    explicit pricesetting(QWidget *parent = nullptr);

    //设置背景
    void setbackground(const QString &filename);

    //更新界面文本
    void updateUI();

    ~pricesetting();

private slots:
    void on_saveBtn_clicked();

    void on_returnBtn_clicked();

private:
    //加载设置
    void loadSettings();

    //保存设置
    void saveSettings();

private:
    Ui::pricesetting *ui;

    int smallmoney = 0;
    int mediummoney = 0;
    int bigmoney = 0;
    int hugemoney = 0;

    // 保存设置到配置文件
    QSettings m_settings;
};

#endif // PRICESETTING_H
