#include "depositview.h"
#include "ui_depositview.h"
#include <QMessageBox>
#include <lockmanager.h>
#include <scrollimagewidget.h>
#include <vedioplayer.h>
#include <msgbox.h>

// 构造函数：初始化界面、柜子状态、轮播图、信号连接和背景
depositView::depositView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::depositView)
    , m_signalMapper(new QSignalMapper(this))
    , m_selectedLockerID(-1)
{
    ui->setupUi(this);

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    passwordPage = new passwordInput(); // 初始化密码输入页面

    const int lockercount = 24; // 设置柜子总数为 24

    LockManager& m_lockerManager = LockManager::instance();
    if (!m_lockerManager.initcheckroom(lockercount)) {

        // 初始化柜子管理失败，弹出错误提示
        QMessageBox::critical(this, LanguageManager::instance().tra("wrong"), LanguageManager::instance().tra("initfail"));
    }

    updateLockerDisplay(); // 初始刷新柜子 UI 状态


    // 创建轮播图控件并添加广告/说明图片
    QWidget *container = ui->picwidget;
    m_imageWidget = new ScrollImageWidget(container);
    m_imageWidget->setGeometry(container->rect());
    m_imageWidget->addImage(":/pic/lockerinfor.png","D:/smartlocker.mp4");
    m_imageWidget->addImage(":/pic/ns2.png","D:/ns2.mp4");
    m_imageWidget->addImage(":/pic/nk.png","D:/nk.mp4");
    m_imageWidget->addImage(":/pic/adv3.png","");
    m_imageWidget->addImage("","");  //测试无图片显示
    m_imageWidget->start(); // 启动自动轮播

    //创建视频播放
    // 正确连接重载信号：使用 static_cast 指定你要的版本
    connect(m_imageWidget,
            static_cast<void (ScrollImageWidget::*)(const QString&)>(&ScrollImageWidget::imageClicked),
            this, [this](const QString& videoPath) {
                auto* player = new vedioplayer(nullptr);
                player->setAttribute(Qt::WA_DeleteOnClose, true);

                connect(player, &vedioplayer::MySignal, this, [this, player]() {
                    player->close();               // 自动 delete
                    m_imageWidget->start();        // ← 恢复轮播的关键一步
                });

                player->setVideoPath(videoPath);
                player->show();
                player->raise();
                player->activateWindow();
            });
    // 设置绿色和红色状态说明块
    ui->green->setStyleSheet("background-color: #7FFF7F; border-radius: 4px; width: 30px; height: 30px;");
    ui->green->setFixedSize(30, 30);
    ui->red->setStyleSheet("background-color: #FF7F7F; border-radius: 4px;width: 30px; height: 30px;");
    ui->red->setFixedSize(30, 30);

    // 连接柜子按钮信号到统一处理槽
    connect(m_signalMapper, SIGNAL(mappedInt(int)), this, SLOT(onLockerButtonClicked(int)));

    // 接收密码页面返回信号
    connect(passwordPage, &passwordInput::Mysignal, this, &depositView::dealpasswordView);

    // 动态绑定所有柜子按钮到 signal mapper
    for (int i = 1; i <= lockercount; ++i) {
        QString btnName = QString("locker%1").arg(i);
        QPushButton *btn = findChild<QPushButton*>(btnName);
        if (btn) {
            m_signalMapper->setMapping(btn, i);
            connect(btn, &QPushButton::clicked, m_signalMapper, static_cast<void(QSignalMapper::*)()>(&QSignalMapper::map));
        }
    }

    // 设置背景图
    setbackground(":/pic/background.png");
}

// 析构函数：释放 UI 资源
depositView::~depositView()
{

    delete ui;
}

// 设置窗口背景图，自适应大小
// @param filename 图片路径
void depositView::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowsize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowsize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

// 柜子按钮点击响应：处理选中逻辑
// 若点击空闲柜子 → 选中；若点击已选柜子 → 取消选中
void depositView::onLockerButtonClicked(int lockerID)
{
    LockManager& m_lockerManager = LockManager::instance();
    QString status = m_lockerManager.getLockerStatus(lockerID);

    if (m_selectedLockerID == lockerID) {
        clearLockerSelection(); // 取消选中
        return;
    }

    if (status == "free") {
        setLockerSelected(lockerID); // 选中空闲柜子
    }
}

// 设置指定柜子为选中状态（绿色边框）
// 自动取消之前选中的柜子
void depositView::setLockerSelected(int lockerID)
{
    if (m_selectedLockerID != -1) {
        clearLockerSelection(); // 先清除旧选中
    }
    m_selectedLockerID = lockerID;

    QPushButton *btn = findChild<QPushButton*>(QString("locker%1").arg(lockerID));
    if (btn) {
        btn->setProperty("selected", true);
        btn->setStyleSheet(
            "background-color: #7FFF7F;"
            "border: 2px solid gray;"
            "border-radius: 4px;"
            );
    }

    ui->confirmBtn->setEnabled(true); // 启用确认按钮
}

// 清除当前选中的柜子样式
// 恢复为其原始状态颜色（绿=空闲，红=占用）
void depositView::clearLockerSelection()
{
    QPushButton *btn = findChild<QPushButton*>(QString("locker%1").arg(m_selectedLockerID));
    LockManager& m_lockerManager = LockManager::instance();
    if (btn) {
        QString status = m_lockerManager.getLockerStatus(m_selectedLockerID);
        QString bgColor = (status == "free") ? "#7FFF7F" : "#FF7F7F";
        btn->setStyleSheet(QString("background-color: %1;").arg(bgColor));
    }
    m_selectedLockerID = -1;
    ui->confirmBtn->setEnabled(false); // 禁用确认按钮
}

// 更新界面文本（支持多语言切换）
void depositView::updateUI()
{
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->leftlocker->setTitle(LanguageManager::instance().tra("leftlocker"));
    ui->rightlocker->setTitle(LanguageManager::instance().tra("rightlocker"));
    ui->greeninform->setText(LanguageManager::instance().tra("greeninform"));
    ui->redinform->setText(LanguageManager::instance().tra("redinform"));
    ui->confirmBtn->setText(LanguageManager::instance().tra("confirm"));
}

// 刷新所有柜子的 UI 显示状态（颜色）
// 根据柜子实际状态设置按钮背景色
void depositView::updateLockerDisplay()
{
    LockManager& m_lockerManager = LockManager::instance();
    for (int lockerId : m_lockerManager.getlockerIds()) {
        QPushButton *btn = findChild<QPushButton*>(QString("locker%1").arg(lockerId));
        if (!btn) continue;

        QString status = m_lockerManager.getLockerStatus(lockerId);
        QString style = (status == "free")
                            ? "background-color: #7FFF7F;"
                            : "background-color: #FF7F7F;";
        btn->setStyleSheet(style);
    }
}

// 返回按钮点击：发出返回信号
void depositView::on_returnBtn_clicked()
{
    emit Mysignal();
}

// 打开密码输入页面
void depositView::showpasswordPage()
{

    passwordPage->setLockerID(m_selectedLockerID);
    this->close();
    passwordPage->show();

}

// 接收密码页面返回信号，返回主界面
void depositView::dealpasswordView()
{
    passwordPage->close();
    this->show();
}

// 显示用户协议弹窗
// 用户必须滑到底并同意协议后才能继续
void depositView::showAgreement()
{
    AgreementDialog dialog(this);

    QRect parentRect = this->geometry();
    QSize dialogSize = dialog.size();

    //计算居中位置
    int x = parentRect.x() + (parentRect.width() - dialogSize.width()) / 2;
    int y = parentRect.y() + (parentRect.height() - dialogSize.height()) / 2;

    //居中显示
    dialog.move(x, y);

    int result = dialog.exec();

    if (result == QDialog::Accepted) {
        showpasswordPage(); // 同意后跳转密码页
    } else {
        // 未同意，弹出警告并重新显示协议
        QMessageBox::warning(this, LanguageManager::instance().tra("warning"), LanguageManager::instance().tra("warninform"));
        showAgreement(); // 强制接受（可替换为退出等逻辑）
    }
}

// 确认按钮点击：弹出用户协议
void depositView::on_confirmBtn_clicked()
{   if(m_selectedLockerID == -1){
        msgbox *msg = new msgbox(this);
        QString iconPath = ":/icon/fail.png";
        msg->setstyle(LanguageManager::instance().tra("warning"), iconPath, LanguageManager::instance().tra("selectlocker"));
        msg->show();
    }else{
        showAgreement();
    }
}
