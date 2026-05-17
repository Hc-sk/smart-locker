#include "admin.h"
#include "ui_admin.h"
#include <QPushButton>
#include <QTextEdit>
#include <report.h>
#include <QMessageBox.h>
#include <mainwindow.h>
#include <QDebug>
#include <adminmenu.h>
#include <msgbox.h>

admin::admin(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::admin)
{
    ui->setupUi(this);

    //去除顶部默认状态栏
    setWindowFlags(Qt::FramelessWindowHint);

    // 动态查找并连接数字按钮 0-9，实现软键盘输入
    for (int i = 0; i <= 9; ++i) {
        QString buttonName = QString("Btn%1").arg(i);
        QPushButton *numBtn = findChild<QPushButton*>(buttonName);
        if (numBtn) {
            connect(numBtn, &QPushButton::clicked, this, [this, i]() {
                ui->passwordEdit->setText(ui->passwordEdit->toPlainText() + QString::number(i));
            });
        }
    }

    // 连接清除按钮：清空密码输入框
    connect(ui->BtnC, &QPushButton::clicked, this, [this]() {
        ui->passwordEdit->clear();
    });

    // 连接回退按钮：删除最后一个字符
    connect(ui->BtnB, &QPushButton::clicked, this, [this]() {
        QString currentText = ui->passwordEdit->toPlainText();
        if (!currentText.isEmpty()) {
            currentText.chop(1);
            ui->passwordEdit->setText(currentText);
        }
    });

    // 设置回撤按钮图标
    QIcon icon2;
    icon2.addFile(":/icon/backspace.png");
    ui->BtnB->setIcon(icon2);
    ui->BtnB->setIconSize(QSize(30, 30));

    // 设置背景图片
    setbackground(":/pic/background.png");

    // 更新界面文本（支持多语言）
    updateUI();
}

// 析构函数：释放 UI 资源
admin::~admin()
{
    delete ui;
}

// 更新按钮和标签文本，适配当前语言
void admin::updateUI() {
    ui->confirmBtn->setText(LanguageManager::instance().tra("confirm"));
    ui->adminlabel->setText(LanguageManager::instance().tra("adminlabel"));
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
}

// 确认按钮点击：验证管理员密码
// 正确密码：123456 或 888888
// 验证通过 → 跳转报表页；失败 → 弹出错误提示
void admin::on_confirmBtn_clicked() {
    QString password = ui->passwordEdit->toPlainText();

    if (password == "123456" || password == "888888") {
        adminMenu *adminmenuPage = new adminMenu();
        this->close();
        adminmenuPage->show();
    } else {
        //使用自定义消息框
        msgbox *msg = new msgbox(this);

        QString iconPath = ":/icon/passwordfail.png";
        msg->setstyle(LanguageManager::instance().tra("wrong"),iconPath,LanguageManager::instance().tra("adminwrong"));
        msg->show();

    }
}

// 设置窗口背景图，自适应窗口大小
void admin::setbackground(const QString &filename) {
    QPixmap pixmap(filename);
    QSize windowsize = this->size();

    // 平滑缩放图片以填充窗口
    QPixmap scaledPixmap = pixmap.scaled(windowsize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

// 返回按钮点击：关闭当前界面，返回主窗口
void admin::on_returnBtn_clicked() {
    emit MySignal();
}

