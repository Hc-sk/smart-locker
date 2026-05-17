#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <retrieveview.h>
#include <depositview.h>
#include <passwordinput.h>
#include <languagemanager.h>
#include <lockmanager.h>
#include <defaultvideo.h>
#include <payview.h>
#include <helpPage.h>
#include <admin.h>
#include <QSerialPort>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    //处理retrieveView页面的槽函数
    void dealretrieveView();

    //处理depositView页面的槽函数
    void dealdepositView();

    //处理helppage页面的槽函数
    void dealhelpPage();

    //处理admin页面的槽函数
    void dealadminPage();

    //处理payView页面的槽函数
    void payView();

    void calculateNextExitTime();
    static bool setServoAngle(int angle);

private slots:

    //跳转到取件页面
    void on_retrieveBtn_clicked();

    //跳转到存件页面
    void on_depositBtn_clicked();

    //更新ui上的文字
    void updateUI();

    //将语言更改为英文
    void on_EnglishBtn_clicked();

    //将语言更改为中文
    void on_chineseBtn_clicked();

    //跳转到日志界面
    void on_viewreport_clicked();

    //连续点击按钮1和按钮2触发事件
    void onEasterEggTriggered();

    //对超时无操作事件进行处理
    void checkInactivity();

    //返回到主界面
    void returnToMain();

    //显示时间
    void settime();

    void on_helpBtn_clicked();

    void onExitTimerTimeout();


protected:

    //捕捉用户操作事件
    bool eventFilter(QObject *obj, QEvent *event) override;

    //窗口显示和隐藏事件
    void showEvent(QShowEvent *event) override;

    //窗口隐藏事件
    void hideEvent(QHideEvent *event) override;
private:
    Ui::MainWindow *ui;

    static QSerialPort *m_serial;
    static bool openSerial();   // 也要改成 static
    static void closeSerial();  // 也要改成 static
    //开始播放视频
    void startVideoPlayback();

    //停止播放视频
    void stopVideoPlayback();

    //重置空闲计时器
    void resetInactivityTimer();

    //声明翻译对象
    LanguageManager &m_langManager = LanguageManager::instance();

    //声明retrieveview窗口
    retrieveView *retrievePage = nullptr;

    //声明depositView窗口
    depositView *depositPage = nullptr;

    //声明帮助页面
    helpPage *help = nullptr;

    //声明管理员密码界面
    admin *adminPage = nullptr;

    //用户空闲检测定时器
    QTimer *m_inactivityTimer;

    //视频播放器
    defaultVideo *m_videoplayer;

    //视频播放状态
    bool m_videoPlaying;

    //声明定时器对象
    QTimer *timer;

    QTimer *exitTimer;

};
#endif // MAINWINDOW_H
