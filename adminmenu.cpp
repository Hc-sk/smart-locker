#include "adminmenu.h"
#include "ui_adminmenu.h"
#include <languagemanager.h>
#include <mainwindow.h>
#include <report.h>
#include <emailconfigdialog.h>
#include <adminlocker.h>
#include <pricesetting.h>
#include <statements.h>

adminMenu::adminMenu(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::adminMenu)
{
    ui->setupUi(this);

    //去除顶部默认状态栏
    setWindowFlags(Qt::FramelessWindowHint);

    updateUI();

    setbackground(":/pic/background.png");
}

adminMenu::~adminMenu()
{
    delete ui;
}

void adminMenu::updateUI(){
    ui->reportBtn->setText(LanguageManager::instance().tra("reportBtn"));
    ui->emailsettingBtn->setText(LanguageManager::instance().tra("emailsetBtn"));
    ui->adminlockerBtn->setText(LanguageManager::instance().tra("adminlockerconfig"));
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->pricesetting->setText(LanguageManager::instance().tra("pricesetlabel"));
    ui->adminmenulabel->setText(LanguageManager::instance().tra("adminMenu"));
    ui->statementsBtn->setText(LanguageManager::instance().tra("reportView"));
}

void adminMenu::setbackground(const QString & filename){
    QPixmap pixmap(filename);
    QSize windowsize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowsize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}



void adminMenu::on_returnBtn_clicked()
{
    MainWindow *mainwindow = new MainWindow();
    this->close();
    mainwindow->show();
}


void adminMenu::on_reportBtn_clicked()
{
    report *reportPage = new report();
    this->close();
    reportPage->show();
}


void adminMenu::on_emailsettingBtn_clicked()
{
    EmailConfigDialog *dialog = new EmailConfigDialog(&LockManager::instance(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose); // 关闭时自动删除对象

    // 关键：当对话框关闭（接受或拒绝）时，触发显示原窗口
    connect(dialog, &QDialog::finished, this, [this]() {
        this->show();  // 对话框关闭后，显示 adminMenu
    });

    this->hide();      // 当前窗口隐藏
    dialog->show();    // 显示设置对话框
}

void adminMenu::on_adminlockerBtn_clicked()
{
    adminlocker *adminlockerPage = new adminlocker();
    this->close();
    adminlockerPage->show();
}


void adminMenu::on_pricesetting_clicked()
{
    pricesetting *pricesettingPage = new pricesetting();
    this->close();
    pricesettingPage->show();
}


void adminMenu::on_statementsBtn_clicked()
{
    statements *statementsPage = new statements();
    statementsPage->show();
    this->close();
}

