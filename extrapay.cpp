#include "extrapay.h"
#include "ui_extrapay.h"
#include <lockmanager.h>
#include <QMessageBox>
#include <mainwindow.h>
#include <msgbox.h>


extrapay::extrapay(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::extrapay)
{
    ui->setupUi(this);

    // 更新界面文本（支持多语言）
    updateUI();

    // 去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    // 监听语言变化信号，动态更新UI
    connect(&LanguageManager::instance(), &LanguageManager::languageChanged, this, &extrapay::updateUI);

    // 设置背景图片
    setbackground(":/pic/background.png");
}

// 析构函数：释放 UI 资源
extrapay::~extrapay()
{
    delete ui;
}

// 更新界面文本，适配当前语言
void extrapay::updateUI()
{
    ui->extraLabel->setText(LanguageManager::instance().tra("extrapay"));
}

// 设置需支付的金额和柜子ID，并显示金额
// @param extramoney 额外费用（单位：元）
// @param lockerID 对应柜子编号
void extrapay::setmoneyid(double extramoney, int lockerID)
{
    m_money = extramoney;
    m_lockerID = lockerID;
    showmoney(); // 刷新金额显示
}

// 设置窗口背景图，自适应大小
// @param filename 图片资源路径
void extrapay::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowsize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowsize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

// 显示需支付的金额（带 $ 符号）
void extrapay::showmoney()
{
    ui->moneyshow->setText(LanguageManager::instance().tra("payformoney") + "¥" + QString::number(m_money));
    ui->confirmBtn->setText(LanguageManager::instance().tra("confirmpay"));
}

// 确认支付按钮点击：释放柜子、弹出提示、返回主界面
void extrapay::on_confirmBtn_clicked()
{
    LockManager& m_lockerManager = LockManager::instance();
    m_lockerManager.releaseLocker(m_lockerID); // 释放柜子占用状态

    msgbox *msg = new msgbox(this);
    QString iconPath = ":/icon/open.png";
    msg->setstyle(LanguageManager::instance().tra("opensuccess"), iconPath, LanguageManager::instance().tra("paysuccess"));
    msg->show();
    MainWindow::setServoAngle(45);
    connect(msg,&msgbox::closed,this,[this](){
        // 跳转回主界面
        MainWindow *mainwindow = new MainWindow();
        this->close();
        mainwindow->show();
    });
}



