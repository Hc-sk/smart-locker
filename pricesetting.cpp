#include "pricesetting.h"
#include "ui_pricesetting.h"
#include <lockmanager.h>
#include <msgbox.h>
#include <languagemanager.h>
#include <adminmenu.h>

pricesetting::pricesetting(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::pricesetting)
    , m_settings(QSettings::IniFormat, QSettings::UserScope, "YourCompany", "PriceSettingApp")
{
    ui->setupUi(this);


    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    setbackground(":/pic/background.png");

    updateUI();

    loadSettings();
}

pricesetting::~pricesetting()
{
    saveSettings();
    delete ui;
}

void pricesetting::on_saveBtn_clicked()
{
    LockManager &lockerManager = LockManager::instance();
    smallmoney = ui->smallBox->value();
    mediummoney = ui->mediumBox->value();
    bigmoney = ui->bigBox->value();
    hugemoney = ui->hugeBox->value();

    if(lockerManager.setlockermoney("small",smallmoney) && lockerManager.setlockermoney("medium",mediummoney) && lockerManager.setlockermoney("big",bigmoney) && lockerManager.setlockermoney("huge",hugemoney)){
        msgbox *msg = new msgbox(this);
        QString iconPath = ":/icon/success_1.png";

        msg->setstyle(LanguageManager::instance().tra("success"), iconPath, LanguageManager::instance().tra("moneysetsuccess"));
        msg->show();

    }
    saveSettings();

    updateUI();

}

void pricesetting::setbackground(const QString &filename){

    QPixmap pixmap(filename);
    QSize windowSize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

void pricesetting::loadSettings()
{
    ui->smallBox->setValue(m_settings.value("smallBoxValue", 0.0).toDouble());
    ui->mediumBox->setValue(m_settings.value("mediumBoxValue", 0.0).toDouble());
    ui->bigBox->setValue(m_settings.value("bigBoxValue", 0.0).toDouble());
    ui->hugeBox->setValue(m_settings.value("hugeBoxValue", 0.0).toDouble());
}

void pricesetting::saveSettings()
{
    m_settings.setValue("smallBoxValue", ui->smallBox->value());
    m_settings.setValue("mediumBoxValue", ui->mediumBox->value());
    m_settings.setValue("bigBoxValue", ui->bigBox->value());
    m_settings.setValue("hugeBoxValue", ui->hugeBox->value());
}

void pricesetting::updateUI(){
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->changeamoutlabel->setText(LanguageManager::instance().tra("changeamount"));
    ui->smalllocker->setText(LanguageManager::instance().tra("smalllocker"));
    ui->mediumlocker->setText(LanguageManager::instance().tra("mediumlocker"));
    ui->biglocker->setText(LanguageManager::instance().tra("biglocker"));
    ui->hugelocker->setText(LanguageManager::instance().tra("hugelocker"));
    ui->saveBtn->setText(LanguageManager::instance().tra("saveconfi"));
}

void pricesetting::on_returnBtn_clicked()
{
    // 返回到管理员菜单
    adminMenu *adminPage = new adminMenu();
    adminPage->show();
    this->close();
}

