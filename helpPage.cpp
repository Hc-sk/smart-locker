#include "helpPage.h"
#include "ui_helpPage.h"
#include <languagemanager.h>
#include <mainwindow.h>


helpPage::helpPage(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::helpPage)
{
    ui->setupUi(this);

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    //默认出现欢迎界面
    currentPage = 0;
    ui->stackedWidget->setCurrentIndex(currentPage);



    updateUI();

    setbackground(":/pic/background.png");
}

helpPage::~helpPage()
{
    delete ui;
}

void helpPage::updateUI(){
    ui->helplabel->setText(LanguageManager::instance().tra("helplabel"));
    ui->welcomeBtn->setText(LanguageManager::instance().tra("welcomeforlabel"));
    ui->callBtn->setText(LanguageManager::instance().tra("call"));
    ui->problemBtn->setText(LanguageManager::instance().tra("problems"));
    ui->useguideBtn->setText(LanguageManager::instance().tra("useguide"));
    ui->welcomelabel->setText(LanguageManager::instance().tra("welcomelabel"));
    ui->useguidelabel->setText(LanguageManager::instance().tra("useguidelabel"));
    ui->problemlabel->setText(LanguageManager::instance().tra("problemslabel"));
    ui->calllabel->setText(LanguageManager::instance().tra("calllabel"));
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
}

void helpPage::setbackground(const QString &filename){
    QPixmap pixmap(filename);
    QSize windowsize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowsize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

void helpPage::on_welcomeBtn_clicked()
{
    currentPage = 0;
    ui->stackedWidget->setCurrentIndex(currentPage);
}


void helpPage::on_useguideBtn_clicked()
{
    currentPage = 1;
    ui->stackedWidget->setCurrentIndex(currentPage);
}


void helpPage::on_problemBtn_clicked()
{
    currentPage = 2;
    ui->stackedWidget->setCurrentIndex(currentPage);
}


void helpPage::on_callBtn_clicked()
{
    currentPage = 3;
    ui->stackedWidget->setCurrentIndex(currentPage);
}

void helpPage::on_returnBtn_clicked()
{
    emit MySignal();
}

