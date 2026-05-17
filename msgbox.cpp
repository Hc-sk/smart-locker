#include "msgbox.h"
#include "ui_msgbox.h"
#include <languagemanager.h>
#include <QScreen>
#include <QGuiApplication>
#include <QShowEvent>
#include <QDebug>
#include <QGraphicsDropShadowEffect>


msgbox::msgbox(QWidget *parent)
    : QWidget(parent, Qt::Dialog | Qt::FramelessWindowHint) // 添加窗口标志
    , ui(new Ui::msgbox)
{
    ui->setupUi(this);

    setAttribute(Qt::WA_DeleteOnClose); // 关闭时自动删除

    // 加载图片
    QPixmap pixmap(":/icon/close.png");

    // 设置图标
    ui->btn_close->setIcon(QIcon(pixmap));

    // 设置图标大小（关键！）
    ui->btn_close->setIconSize(ui->btn_close->size());

    // 在构造函数或 UI 设计中设置
    ui->label_icon->setScaledContents(true);        // 自动缩放内容
    ui->label_icon->setAlignment(Qt::AlignCenter);  // 居中
    updateUI();

}

msgbox::~msgbox()
{
    delete ui;
}

void msgbox::setsize(int x , int y){
    ui->label_icon->setFixedSize(x,y);
}

void msgbox::updateUI(){
    ui->btn_confirm->setText(LanguageManager::instance().tra("confirm"));
}

void msgbox::setstyle(const QString &title, const QString &iconfilename, const QString &msg){
    ui->label_title->setText(title);

    QPixmap pixmap(iconfilename);

    ui->label_icon->setPixmap(pixmap);

    ui->label_tips->setText(msg);
}

void msgbox::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);

    // 延迟执行，确保布局完成
    QMetaObject::invokeMethod(this, [this]() {
        QWidget *parent = parentWidget();
        if (parent) {
            // 获取父窗口的全局中心点
            QPoint parentCenter = parent->mapToGlobal(parent->rect().center());

            // 计算消息框左上角
            QPoint topLeft(
                parentCenter.x() - width() / 2,
                parentCenter.y() - height() / 2
                );

            // 移动到全局坐标
            move(topLeft);
        } else {
            // 无父窗口则居中主屏
            QScreen *screen = QGuiApplication::primaryScreen();
            if (screen) {
                QRect rect = screen->geometry();
                move((rect.width() - width()) / 2, (rect.height() - height()) / 2);
            }
        }
    }, Qt::QueuedConnection);
}

void msgbox::on_btn_confirm_clicked()
{
    this->close();

    //发出关闭信号
    emit closed();
}


void msgbox::on_btn_close_clicked()
{
    this->close();
}
