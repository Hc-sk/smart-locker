#include "payview.h"
#include "ui_payview.h"
#include <QMessageBox>
#include <QPixmap>
#include <QDebug>
#include <lockmanager.h>
#include <mainwindow.h>
#include <msgbox.h>


payView::payView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::payView)
{
    ui->setupUi(this);

    setWindowTitle("SmartLocker");

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    // 初始化界面状态
    updateUI();
    ui->confirmBtn->setEnabled(true);

    // 监听语言切换信号，实现多语言动态更新
    connect(&LanguageManager::instance(), &LanguageManager::languageChanged,
            this, &payView::updateUI);

    // 设置背景图片
    setbackground(":/pic/background.png");
}

// 析构函数：释放UI资源
payView::~payView()
{
    delete ui;
}

// 设置窗口背景图
void payView::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowSize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

// 更新界面文本（支持中英文切换）
void payView::updateUI()
{
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->confirmBtn->setText(LanguageManager::instance().tra("confirmpay"));
    ui->paylabel->setText(LanguageManager::instance().tra("paylabel"));
}

// 显示应支付金额（根据柜子尺寸计算）
void payView::showpaymoney()
{
    LockManager& lockerManager = LockManager::instance();
    int money = lockerManager.getLockermoney(m_lockerID);

    // 更新界面显示支付信息
    QString payText = LanguageManager::instance().tra("payformoney") + "¥" + QString::number(money);
    ui->lockerinform->setText(payText);
}

// 设置柜子ID并立即显示对应费用
void payView::setLockeID(int lockerID)
{
    m_lockerID = lockerID;
    showpaymoney();  // 自动刷新金额显示
}

// 设置柜子密码（用于后续状态更新）
void payView::setLockerPassword(QString password)
{
    m_password = password;
}

void payView::setLockerIdAddress(QString address){
    m_address = address;
}

// 点击返回按钮：发出返回信号，返回上一页面
void payView::on_returnBtn_clicked()
{
    emit Mysginal();  // 发出自定义信号
}

// 点击确认支付按钮：执行支付逻辑
void payView::on_confirmBtn_clicked()
{
    LockManager& lockerManager = LockManager::instance();

    // 调用柜子管理器更新状态（标记为已占用）
    if (lockerManager.updateLockerStatus(m_lockerID, "occpuied",m_address, m_password)) {

    msgbox *msg = new msgbox(this);
    msg->setsize(54,42);

    QString iconPath = ":/icon/success.png";
    msg->setstyle(LanguageManager::instance().tra("payinform"),iconPath,LanguageManager::instance().tra("paysuccess"));
    msg->show();
    MainWindow::setServoAngle(45);

    connect(msg, &msgbox::closed, this, [this]() {

    // 跳转回主界面
    MainWindow *mainwindow = new MainWindow();
    mainwindow->show();
    this->close();
    });

    }else{
        //支付失败逻辑
    }

    // 防止重复点击：禁用确认按钮
    ui->confirmBtn->setEnabled(false);
}
