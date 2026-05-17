#include "adminlocker.h"
#include "ui_adminlocker.h"
#include <languagemanager.h>
#include <lockmanager.h>
#include <adminmenu.h>

adminlocker::adminlocker(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::adminlocker)
    , m_selectedLockerID(-1)
    , m_signalMapper(new QSignalMapper(this))
{
    ui->setupUi(this);

    //除去顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    updateUI();

    // 设置柜子总数为24
    const int lockercount = 24;
    updateLockerDisplay();

    ui->detailBtn->setEnabled(false);
    ui->sendEmailBtn->setEnabled(false);


    // 连接柜子按钮信号到统一处理槽
    connect(m_signalMapper, SIGNAL(mappedInt(int)), this, SLOT(onLockerButtonClicked(int)));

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

adminlocker::~adminlocker()
{
    delete ui;
}


void adminlocker::updateUI(){
    ui->adminlockerlabel->setText(LanguageManager::instance().tra("adminlockerlabel"));
    ui->clearBtn->setText(LanguageManager::instance().tra("empty"));
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->showtimeBtn->setText(LanguageManager::instance().tra("showtime"));
    ui->detailBtn->setText(LanguageManager::instance().tra("showdetail"));
    ui->sendEmailBtn->setText(LanguageManager::instance().tra("sendemail"));
}

//更新柜子状态ui
void adminlocker::updateLockerDisplay(){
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

void adminlocker::on_returnBtn_clicked()
{
    adminMenu *adminMenuPage = new adminMenu();
    adminMenuPage->show();
    this->close();
}


void adminlocker::on_clearBtn_clicked()
{
    LockManager& m_lockerManger = LockManager::instance();
    for(int lockerId = 1; lockerId <= 24; lockerId++){
        if(m_lockerManger.getLockerStatus(lockerId) == "occpuied"){
            m_lockerManger.releaseLocker(lockerId);
        }
    }
    updateLockerDisplay();
}


void adminlocker::on_showtimeBtn_clicked()
{
    LockManager& lockerManager = LockManager::instance();
    m_showingTimes = !m_showingTimes;

    for (int lockerId = 1; lockerId <= 24; ++lockerId) {
        QPushButton *btn = findChild<QPushButton*>(QString("locker%1").arg(lockerId));
        if (!btn) continue;

        if (m_showingTimes) {
            int hours = lockerManager.getLockerlasttime(lockerId);
            btn->setText(QString::number(hours));
        } else {
            btn->setText("");
        }
    }
}

// 设置指定柜子为选中状态（绿色边框）
// 自动取消之前选中的柜子
void adminlocker::setLockerSelected(int lockerID)
{
    if (m_selectedLockerID != -1) {
        clearLockerSelection(); // 先清除旧选中
    }
    m_selectedLockerID = lockerID;

    LockManager& m_lockerManager = LockManager::instance();

    QPushButton *btn = findChild<QPushButton*>(QString("locker%1").arg(lockerID));
    QString bgColor = (m_lockerManager.getLockerStatus(m_selectedLockerID) == "free") ? "#7FFF7F" : "#FF7F7F"; // 根据状态设置背景色)

    if (btn) {
        btn->setProperty("selected", true);
        btn->setStyleSheet(
            QString("background-color: %1;"
            "border: 2px solid gray;"
            "border-radius: 4px;")
            .arg(bgColor)
            );
    }
    ui->detailBtn->setEnabled(true); // 启用确认按钮
    ui->sendEmailBtn->setEnabled(true); // 启用发送邮件按钮
    ui->lockerdetail->clear(); // 清除详情文本
}

// 清除当前选中的柜子样式
// 恢复为其原始状态颜色（绿=空闲，红=占用）
void adminlocker::clearLockerSelection()
{
    QPushButton *btn = findChild<QPushButton*>(QString("locker%1").arg(m_selectedLockerID));
    LockManager& m_lockerManager = LockManager::instance();
    if (btn) {
        QString status = m_lockerManager.getLockerStatus(m_selectedLockerID);
        QString bgColor = (status == "free") ? "#7FFF7F" : "#FF7F7F";
        btn->setStyleSheet(QString("background-color: %1;").arg(bgColor));
    }
    m_selectedLockerID = -1;
    ui->detailBtn->setEnabled(false); // 禁用确认按钮
    ui->sendEmailBtn->setEnabled(false); // 禁用发送邮件按钮
    ui->lockerdetail->clear(); // 清除详情文本
}

// 柜子按钮点击响应：处理选中逻辑
// 若点击空闲柜子 → 选中；若点击已选柜子 → 取消选中
void adminlocker::onLockerButtonClicked(int lockerID)
{
    LockManager& m_lockerManager = LockManager::instance();
    QString status = m_lockerManager.getLockerStatus(lockerID);

    if (m_selectedLockerID == lockerID) {
        clearLockerSelection(); // 取消选中
        return;
    }else{
        setLockerSelected(lockerID); // 选中空闲柜子
    }
}


void adminlocker::on_detailBtn_clicked()
{

    LockManager& m_lockerManager = LockManager::instance();

    LockerUserInfo userinfo = m_lockerManager.getUserLockerInfo(m_selectedLockerID);

    QString infoText;

        if(userinfo.password.isEmpty()){
            infoText = QString("%1 %2").arg(LanguageManager::instance().tra("lockerzh")).arg(m_selectedLockerID);;
        } else {
            infoText = QString("%1 %2\n %3: %4\n%5: %6\n%7: %8")
                .arg(LanguageManager::instance().tra("lockerzh"))
                .arg(m_selectedLockerID)
                .arg(LanguageManager::instance().tra("passwordzh"))
                .arg(userinfo.password)
                .arg(LanguageManager::instance().tra("storetimezh"))
                .arg(userinfo.storeTime.toString())
                .arg(LanguageManager::instance().tra("emailzh"))
                .arg(userinfo.email);
        }
        ui->lockerdetail->setText(infoText);
        ui->lockerdetail->setWordWrap(true);

}


void adminlocker::on_sendEmailBtn_clicked()
{
    LockManager& m_lockerManager = LockManager::instance();

    QString email = m_lockerManager.getUserLockerInfo(m_selectedLockerID).email;

    bool success = m_lockerManager.sendReminderEmail(m_selectedLockerID, email);

    if(success){
        ui->lockerdetail->setText(LanguageManager::instance().tra("email_sent_success"));
    }else
    {
        ui->lockerdetail->setText(LanguageManager::instance().tra("email_sent_fail"));
    }
}


void adminlocker::setbackground(const QString &filename){
    QPixmap pixmap(filename);
    QSize windowsize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowsize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

