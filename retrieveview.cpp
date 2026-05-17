#include "retrieveview.h"
#include "ui_retrieveview.h"
#include <lockmanager.h>
#include <QMessageBox>
#include <extrapay.h>
#include <QDebug>
#include <msgbox.h>
#include <mainwindow.h>
// 定义颜色数组（四种柜子颜色对应）
const QStringList retrieveView::m_colorlist = {
    "#FF7F7F",  // 粉红
    "#FFFF33",  // 黄色
    "#00BBFF",  // 蓝色
    "#00FF00"   // 绿色
};

// 构造函数：初始化取件页面
retrieveView::retrieveView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::retrieveView)
    , m_signalMapper(new QSignalMapper(this))
    , m_selectedColorID(-1)
{
    ui->setupUi(this);

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    // 初始化按钮状态：结束和继续按钮默认禁用
    ui->fininshBtn->setEnabled(false);
    ui->continueBtn->setEnabled(false);

    // 设置输入密码页面为第一页
    currentPage = 1;
    ui->stackedWidget->setCurrentIndex(currentPage);

    // 连接信号映射器，将按钮点击映射到 onLockerButtonClicked(int)
    connect(m_signalMapper, SIGNAL(mappedInt(int)), this, SLOT(onLockerButtonClicked(int)));

    // 将四个颜色按钮绑定到 QSignalMapper，实现统一处理
    for (int i = 1; i <= 4; ++i) {
        QString btnName = QString("Btn%1").arg(i);
        QPushButton *btn = findChild<QPushButton*>(btnName);
        if (btn) {
            m_signalMapper->setMapping(btn, i);
            connect(btn, &QPushButton::clicked, m_signalMapper, static_cast<void(QSignalMapper::*)()>(&QSignalMapper::map));

        }
    }

    // 显示颜色按钮并设置样式
    showColorBtn();

    // 监听密码输入框变化：当输入8位密码且颜色已选中时启用按钮
    connect(ui->password, &QLineEdit::textChanged, [this](const QString &text) {
        bool hasValidColor = m_selectedColorID != -1;
        bool hasValidLength = text.length() == 8;
        ui->fininshBtn->setEnabled(hasValidColor && hasValidLength);
        ui->continueBtn->setEnabled(hasValidColor && hasValidLength);
        if(hasValidColor && hasValidLength)
        {
            currentPage = 0;
            ui->stackedWidget->setCurrentIndex(currentPage);
        }else{
            currentPage = 1;
            ui->stackedWidget->setCurrentIndex(currentPage);
        }
    });


    // 设置背景图片
    setbackground(":/pic/background.png");

    // 动态连接数字按钮 0-9
    for (int i = 0; i <= 9; ++i) {
        QString buttonName = QString("btn%1").arg(i);
        QPushButton *numBtn = findChild<QPushButton*>(buttonName);
        if (numBtn) {
            connect(numBtn, &QPushButton::clicked, this, [this, i]() {
                QString current = ui->password->text();
                if (current.length() < 8) {
                    ui->password->setText(current + QString::number(i));
                }
            });
        }
    }

    // 连接清除按钮 C：清空输入
    connect(ui->btnC, &QPushButton::clicked, this, [this]() {
        ui->password->clear();
    });

    // 连接退格按钮 B：删除最后一位
    connect(ui->btnB, &QPushButton::clicked, this, [this]() {
        QString currentText = ui->password->text();
        if (!currentText.isEmpty()) {
            currentText.chop(1);
            ui->password->setText(currentText);
        }
    });

    // 设置回撤按钮图标
    QIcon icon2;
    icon2.addFile(":/icon/backspace.png");
    ui->btnB->setIcon(icon2);
    ui->btnB->setIconSize(QSize(25, 25));

    // 更新UI文本（支持多语言）
    updateUI();
}

// 析构函数
retrieveView::~retrieveView()
{
    delete ui;
}

// 槽函数：处理颜色按钮点击事件
void retrieveView::onLockerButtonClicked(int colorID)
{
    // 若点击的是当前已选中的按钮，则取消选中
    if (m_selectedColorID == colorID) {
        clearColorSelection();
    } else {
        setColorSelected(colorID);
    }

    bool hasValidColor = m_selectedColorID != -1;

    // 检查密码长度是否为6或8位
    bool hasValidLength = ui->password->text().length() == 8 || ui->password->text().length() == 6;
    ui->fininshBtn->setEnabled(hasValidColor && hasValidLength);
    ui->continueBtn->setEnabled(hasValidColor && hasValidLength);
    if(hasValidColor && hasValidLength)
    {
        currentPage = 0;
        ui->stackedWidget->setCurrentIndex(currentPage);
    }else{
        currentPage = 1;
        ui->stackedWidget->setCurrentIndex(currentPage);
    }

}

// 清除颜色选中状态
void retrieveView::clearColorSelection()
{
    QPushButton *btn = findChild<QPushButton*>(QString("Btn%1").arg(m_selectedColorID));
    if (btn) {
        QString originalColor = m_colorlist[m_selectedColorID - 1];
        btn->setStyleSheet(QString("background-color: %1").arg(originalColor));
    }
    m_selectedColorID = -1;
    ui->fininshBtn->setEnabled(false);
    ui->continueBtn->setEnabled(false);
}

// 设置颜色为选中状态
void retrieveView::setColorSelected(int colorID)
{
    // 先清除之前的选中状态
    if (m_selectedColorID != -1) {
        clearColorSelection();
    }

    m_selectedColorID = colorID;

    QPushButton *btn = findChild<QPushButton*>(QString("Btn%1").arg(colorID));
    if (btn) {
        QString originalColor = m_colorlist[colorID - 1];
        btn->setStyleSheet(QString(R"(
            QPushButton {
                background-color: %1;
                border: 2px solid gray;
                border-radius: 4px;
            }
        )").arg(originalColor));
    }
}

// 更新界面文本（支持多语言切换）
void retrieveView::updateUI()
{
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->fininshBtn->setText(LanguageManager::instance().tra("finish"));
    ui->continueBtn->setText(LanguageManager::instance().tra("continue_1"));
    ui->informlabel->setText(LanguageManager::instance().tra("passwordpls"));
}

// 返回按钮点击：发出返回信号
void retrieveView::on_returnBtn_clicked()
{
    emit Mysignal();
    ui->password->clear();
}

// 初始化单个颜色按钮的样式和大小
void retrieveView::initcolorBtn(QPushButton *btn,QString color)
{
    btn->setStyleSheet(QString("QPushButton {"
                               "background-color: %1;"
                               "width: 30px;"
                               "height: 30px;"
                               "}").arg(color));
    btn->setFixedSize(30, 30);
}

// 批量显示并初始化颜色按钮
void retrieveView::showColorBtn()
{
    for (int i = 0; i < 4; ++i) {
        QString btnName = QString("Btn%1").arg(i + 1);
        QPushButton *btn = findChild<QPushButton*>(btnName);
        if (btn) {
            initcolorBtn(btn, m_colorlist[i]);
        }
    }
}


// “完成”按钮点击：验证密码并处理取件逻辑
void retrieveView::on_fininshBtn_clicked()
{
    QString password_1 = ui->password->text();
    QString password_2 = QString::number(m_selectedColorID);
    QString password = password_1 + password_2;

    LockManager& lockerManager = LockManager::instance();
    int locker_id = lockerManager.checkMode(password);  // 根据密码查找柜子ID

    if (locker_id == -1) {

     qDebug() << "id为-1" ;
        msgbox *msg = new msgbox(this);
        QString iconPath = ":/icon/retrievefail.png";
        msg->setstyle(LanguageManager::instance().tra("wrong"),
                            iconPath,
                            LanguageManager::instance().tra("retrievefail"));
        msg->show();

        connect(msg,&msgbox::closed,this,[this](){
            currentPage = 1;
            ui->stackedWidget->setCurrentIndex(currentPage);
        });
    } else {
        // 获取存储时长（小时）
        int hours = lockerManager.getLockerlasttime(locker_id);
        qDebug() << "存储时间为：" << hours << "小时";

        if (hours <= 24) {
            // 未超时：直接释放柜子
             qDebug() << "存储时间为：" << hours << "小时";
            lockerManager.releaseLocker(locker_id);

            msgbox *msg = new msgbox(this);
            QString iconPath = ":/icon/open.png";
            msg->setstyle(LanguageManager::instance().tra("opensuccess"),
                                iconPath,
                                LanguageManager::instance().tra("finishdep"));
            msg->show();
 MainWindow::setServoAngle(20);
            connect(msg,&msgbox::closed,this,[this](){
                //返回上一页
                on_returnBtn_clicked();
            });
        } else {
            // 超时：跳转至额外支付页面
            int extrahours = hours - 24;
            double money = extrahours * 0.1;  // 每超一小时 0.1 元
            extrapay *extraPage = new extrapay();
            extraPage->setmoneyid(money, locker_id);
            this->close();
            extraPage->show();
        }
    }
}

// “继续存放”按钮点击
void retrieveView::on_continueBtn_clicked()
{
    QString password_1 = ui->password->text();
    QString password_2 = QString::number(m_selectedColorID);
    QString password = password_1 + password_2;

    LockManager& lockerManager = LockManager::instance();
    int locker_id = lockerManager.checkMode(password);

    if (locker_id == -1) {

        //密码错误
        msgbox *msg = new msgbox(this);
        QString iconPath = ":/icon/retrievefail.png";
        msg->setstyle(LanguageManager::instance().tra("wrong"),iconPath,LanguageManager::instance().tra("retrievefail"));
        msg->show();

        connect(msg,&msgbox::closed,this,[this](){
            currentPage = 1;
            ui->stackedWidget->setCurrentIndex(currentPage);
        });

    } else {
        //记录日志
        lockerManager.logOperation("again",locker_id,"depositview again");

        msgbox *msg = new msgbox(this);
        QString iconPath = ":/icon/open.png";
        msg->setstyle(LanguageManager::instance().tra("opensuccess"),
                            iconPath,
                            LanguageManager::instance().tra("continuestore"));
        msg->show();
 MainWindow::setServoAngle(20);
        connect(msg,&msgbox::closed,this,[this](){
            on_returnBtn_clicked();
        });
    }
}

// 设置背景图片（可复用）
void retrieveView::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowSize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}
