#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <report.h>
#include <admin.h>
#include <emailconfigdialog.h>
#include <QScreen>
#include <adminlocker.h>
#include <helpPage.h>

QSerialPort *MainWindow::m_serial = nullptr;
// 构造函数：初始化主窗口和页面对象
// 设置按钮图标、连接信号与槽、更新界面语言
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_videoPlaying(false)
    , exitTimer(nullptr)
{
    ui->setupUi(this);
    if (!openSerial()) {
        // 可以弹窗或日志
        qWarning() << "串口打开失败";
        // ui->someStatusLabel->setText("串口失败");
    }

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);



    //初始化视频播放计时器
    m_inactivityTimer = new QTimer(this);

    //半分钟无操作触发
    m_inactivityTimer->setInterval(30 * 1000);

    // 初始化视频播放器
    m_videoplayer = new defaultVideo(this);
    m_videoplayer->setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    connect(m_videoplayer, &defaultVideo::userActivity, this, &MainWindow::returnToMain);

    connect(m_inactivityTimer,&QTimer::timeout,this,&MainWindow::checkInactivity);

    this->installEventFilter(this);

    // 创建各页面
    retrievePage = new retrieveView();
    depositPage = new depositView();
    help = new helpPage();
    adminPage = new admin();

    // 设置取件按钮图标
    QIcon icon1;
    icon1.addFile(":/icon/retrieve2");
    ui->retrieveBtn->setIcon(icon1);
    ui->retrieveBtn->setIconSize(QSize(48, 48));

    // 设置存件按钮图标
    QIcon icon2;
    icon2.addFile(":/icon/deposit2");
    ui->depositBtn->setIcon(icon2);
    ui->depositBtn->setIconSize(QSize(48, 48));

    // 连接语言切换按钮信号
    connect(ui->EnglishBtn, &QPushButton::clicked, this, &MainWindow::on_EnglishBtn_clicked);
    connect(ui->chineseBtn, &QPushButton::clicked, this, &MainWindow::on_chineseBtn_clicked);

    // 连接语言变化信号，实现界面实时更新
    connect(&LanguageManager::instance(), &LanguageManager::languageChanged, this, &MainWindow::updateUI);

    // 连接子页面信号，处理页面关闭后返回主界面
    connect(retrievePage, &retrieveView::Mysignal, this, &MainWindow::dealretrieveView);
    connect(depositPage, &depositView::Mysignal, this, &MainWindow::dealdepositView);
    connect(help,&helpPage::MySignal,this,&MainWindow::dealhelpPage);
    connect(adminPage,&admin::MySignal,this,&MainWindow::dealadminPage);


    // 初始化界面语言
    updateUI();

    //设置显示时间
    settime();

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::settime);
    timer->start(1000); // 每秒更新一次时间

    calculateNextExitTime();

}
MainWindow::~MainWindow()
{
    closeSerial();
    // 清理资源
    if (m_videoplayer) {
        m_videoplayer->close();
        delete m_videoplayer;
    }
    delete m_inactivityTimer;
}
// 处理取件页面关闭信号：关闭取件页，显示主窗口
void MainWindow::dealretrieveView()
{
    retrievePage->close();
    this->show();
}
bool MainWindow::openSerial()
{
    if (m_serial == nullptr) {
        m_serial = new QSerialPort();
    }

    if (m_serial->isOpen()) return true;

    m_serial->setPortName("COM3");           // ← 你的固定端口
    m_serial->setBaudRate(QSerialPort::Baud115200);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serial->open(QIODevice::ReadWrite)) {
        qWarning() << "串口打开失败:" << m_serial->errorString();
        return false;
    }

    qDebug() << "串口已打开";
    return true;
}

void MainWindow::closeSerial()
{
    if (m_serial && m_serial->isOpen()) {
        m_serial->close();
        qDebug() << "串口已关闭";
    }
    // 可选：delete m_serial; 但通常留到程序结束自动析构
}

// static 转动函数
bool MainWindow::setServoAngle(int angle)
{
    if (m_serial == nullptr || !m_serial->isOpen()) {
        // 可以在这里尝试重开（视需求）
        if (!openSerial()) {
            qWarning() << "无法打开串口，无法发送角度";
            return false;
        }
    }

    angle = qBound(0, angle, 90);  // 或 90，根据你的硬件

    QByteArray data = QString("%1\n").arg(angle).toUtf8();

    qint64 bytes = m_serial->write(data);
    if (bytes == -1) {
        qWarning() << "发送失败:" << m_serial->errorString();
        return false;
    }

    m_serial->waitForBytesWritten(50);
    qDebug() << "已发送角度:" << angle;
    return true;
}
// 处理存件页面关闭信号：关闭存件页，显示主窗口
void MainWindow::dealdepositView()
{
    depositPage->close();
    this->show();
}

void MainWindow::dealhelpPage(){
    help->close();
    this->show();
}

void MainWindow::dealadminPage(){
    adminPage->close();
    this->show();
}

// 更新界面文本（支持多语言切换）
// 同时更新子页面语言设置
void MainWindow::updateUI()
{
    ui->depositBtn->setText(LanguageManager::instance().tra("deposit"));
    ui->retrieveBtn->setText(LanguageManager::instance().tra("retrieve"));
    ui->viewreport->setText(LanguageManager::instance().tra("viewreport"));
    ui->welcomeLabel->setText(LanguageManager::instance().tra("welcome"));
    ui->selectlanguage->setText(LanguageManager::instance().tra("selectlanguage"));
    ui->helpBtn->setText(LanguageManager::instance().tra("help"));

    // 同步更新子页面语言
    retrievePage->updateUI();
    depositPage->updateUI();
    adminPage->updateUI();
    help->updateUI();
}

// 点击取件按钮：隐藏主窗口，显示取件页面
void MainWindow::on_retrieveBtn_clicked()
{
    this->close();
    retrievePage->show();
}

// 点击存件按钮：隐藏主窗口，显示存件页面
void MainWindow::on_depositBtn_clicked()
{
    this->close();
    depositPage->show();
}

// 切换为英文界面
void MainWindow::on_EnglishBtn_clicked()
{
    LanguageManager::instance().setLanguage("en_US");
    updateUI();
}

// 切换为中文界面
void MainWindow::on_chineseBtn_clicked()
{
    LanguageManager::instance().setLanguage("zh_CN");
    updateUI();
}

// 点击查看报表按钮：跳转到管理员页面
void MainWindow::on_viewreport_clicked()
{
    this->close();
    adminPage->show();
}

void MainWindow::onEasterEggTriggered()
{
    EmailConfigDialog dialog(&LockManager::instance(), this);
    dialog.exec(); // 模态运行，阻塞直到关闭
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    resetInactivityTimer(); // 窗口显示时启动空闲检测
}

void MainWindow::hideEvent(QHideEvent *event)
{
    QMainWindow::hideEvent(event);
    m_inactivityTimer->stop(); // 窗口隐藏时停止空闲检测
}


bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    // 捕获用户操作事件
    switch (event->type()) {
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::KeyPress:
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
        resetInactivityTimer(); // 重置空闲计时器
        break;
    default:
        break;
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::resetInactivityTimer()
{
    // 重置空闲计时器
    if (m_videoPlaying) {
        returnToMain(); // 如果正在播放视频，返回主界面
    } else {
        m_inactivityTimer->start(); // 重新开始计时
    }
}


void MainWindow::checkInactivity()
{
    // 检测到用户空闲，开始播放视频
    if (!m_videoPlaying) {
        startVideoPlayback();
    }
}


void MainWindow::startVideoPlayback()
{
    m_videoPlaying = true;

    this->hide(); // 先隐藏主窗口

    // 设置视频播放器大小为应用窗口期望的分辨率（例如 1920x1080）
    m_videoplayer->resize(800, 600); // 根据你的 UI 设计调整

    // 可选：居中显示（如果屏幕更大）
    QRect screenRect = QApplication::primaryScreen()->geometry();
    m_videoplayer->move(
        screenRect.center().x() - m_videoplayer->width() / 2,
        screenRect.center().y() - m_videoplayer->height() / 2
        );

    m_videoplayer->setVideoPath("D:/ns2.mp4");
    m_videoplayer->show();        // 普通显示
    m_videoplayer->raise();
    m_videoplayer->activateWindow();
}


void MainWindow::stopVideoPlayback()
{
    // 停止播放视频
    if (m_videoPlaying) {
        m_videoplayer->stop();
        m_videoplayer->hide();
        m_videoPlaying = false;
    }
}


void MainWindow::returnToMain()
{
    // 返回主界面
    stopVideoPlayback();
    this->show();
    resetInactivityTimer(); // 重新开始空闲检测
}

void MainWindow::settime(){
    QDateTime now = QDateTime::currentDateTime();
    QString dateTimeString = now.toString(Qt::ISODate);

    QString customFormat = now.toString("yyyy-MM-dd HH:mm:ss");

    ui->showtime->setText(customFormat);

}


//打开用户帮助界面
void MainWindow::on_helpBtn_clicked()
{
    help->show();
    this->close();
}

//定时关闭程序
void MainWindow::onExitTimerTimeout(){

    QApplication::quit();
}

//计算下一次退出时间
void MainWindow::calculateNextExitTime(){
    QTime exitTime(10,00,0);

    //获取当前时间
    QTime currentTime = QTime::currentTime();
    QDate currentDate = QDate::currentDate();

    QDateTime nextExitDateTime;

    if(currentTime < exitTime){
        //如果今天还没到退出时间，则设置为今天的退出时间
        nextExitDateTime = QDateTime(currentDate,exitTime);
    }else{
        //如果今天已经过了退出时间，则设置为明天的退出时间
        nextExitDateTime = QDateTime(currentDate.addDays(1),exitTime);
    }

    //计算距离下一次退出时间的毫秒数
    int msecToExit = QDateTime::currentDateTime().msecsTo(nextExitDateTime);

    //设置退出定时器
    if(exitTimer){
        exitTimer->stop();
        delete exitTimer;
    }


    exitTimer = new QTimer(this);
    exitTimer->setSingleShot(true);
    connect(exitTimer,&QTimer::timeout,this,&MainWindow::onExitTimerTimeout);
    exitTimer->start(msecToExit);

}
