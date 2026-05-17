#include "defaultvideo.h"
#include "ui_defaultvideo.h"
#include <QVBoxLayout>

defaultVideo::defaultVideo(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::defaultVideo)
{
    ui->setupUi(this);
    setWindowTitle("SmartLocker");


    //创建控件
    m_widget = new QVideoWidget(this);
    m_widget->setAspectRatioMode(Qt::KeepAspectRatioByExpanding);
    m_widget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // 添加到布局中
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_widget);
    this->setLayout(layout); // 设置主布局

    layout->setContentsMargins(0, 0, 0, 0); // 四边边距归零
    layout->setSpacing(0);                  // 控件间距归零

    //创建媒体播放器
    m_player = new QMediaPlayer(this);
    m_player->setVideoOutput(m_widget);

    //设置循环播放
    connect(m_player, &QMediaPlayer::mediaStatusChanged, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia) {
            m_player->setPosition(0);
            m_player->play();
        }
    });

    // 安装事件过滤器捕获用户操作
    m_widget->installEventFilter(this);
    this->installEventFilter(this);
}

defaultVideo::~defaultVideo()
{
    delete ui;
}

//设置视频播放路径
void defaultVideo::setVideoPath(const QString &path){
    m_player->setSource(QUrl::fromLocalFile(path));
    m_player->play();
}


void defaultVideo::stop()
{
    m_player->stop();
}

bool defaultVideo::eventFilter(QObject *obj, QEvent *event)
{
    // 检测用户操作
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
    case QEvent::KeyPress:
    case QEvent::TouchBegin:
        emit userActivity(); // 发出用户操作信号
        return true; // 事件已处理
    default:
        break;
    }
    return QWidget::eventFilter(obj, event);
}
