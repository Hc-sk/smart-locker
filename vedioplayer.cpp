#include "vedioplayer.h"
#include "ui_vedioplayer.h"
#include <QVBoxLayout>
#include <QFileInfo>
#include <depositview.h>

vedioplayer::vedioplayer(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::vedioplayer)
{
    ui->setupUi(this);
    setWindowTitle("SmartLocker");
    setbackground(":/pic/background.png");

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    // 创建控件
    videoWidget = new QVideoWidget(this);
    videoWidget->setAspectRatioMode(Qt::KeepAspectRatioByExpanding);

    player = new QMediaPlayer(this);
    player->setVideoOutput(videoWidget);

    // 创建进度条和按钮
    progressSlider = new QSlider(Qt::Horizontal, this);
    progressSlider->setRange(0, 0); // 初始范围设为0-0
    progressSlider->setStyleSheet("QSlider::groove:horizontal {"
                                  "height: 8px;"
                                  "background: #D3D3D3;"
                                  "border-radius: 4px;"
                                  "}"
                                  "QSlider::handle:horizontal {"
                                  "width: 16px;"
                                  "margin: -6px 0;"
                                  "background: #4A90E2;"
                                  "border-radius: 8px;"
                                  "}"
                                  "QSlider::sub-page:horizontal {"
                                  "background: #4A90E2;"
                                  "border-radius: 4px;"
                                  "}");

    playButton = new QPushButton(this);
    playButton->setIcon(QIcon(":/icon/play.png")); // 准备播放图标资源
    playButton->setIconSize(QSize(32, 32));
    playButton->setFixedSize(40, 40);
    playButton->setStyleSheet("QPushButton {"
                              "background: transparent;"
                              "border: none;"
                              "}");

    // 创建控制面板布局
    QHBoxLayout *controlLayout = new QHBoxLayout;
    controlLayout->addWidget(playButton);
    controlLayout->addWidget(progressSlider);
    controlLayout->setContentsMargins(10, 0, 10, 10);

    // 主布局
    QVBoxLayout *mainLayout = new QVBoxLayout(ui->centraWidget);
    mainLayout->addWidget(videoWidget, 95); // 视频占95%空间
    mainLayout->addLayout(controlLayout, 5); // 控制栏占5%空间
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    ui->centraWidget->setLayout(mainLayout);

    // 连接信号槽
    connect(player, &QMediaPlayer::positionChanged, this, &vedioplayer::onPositionChanged);
    connect(player, &QMediaPlayer::durationChanged, this, &vedioplayer::onDurationChanged);
    connect(progressSlider, &QSlider::sliderMoved, this, &vedioplayer::onSliderMoved);
    connect(playButton, &QPushButton::clicked, this, &vedioplayer::onPlayButtonClicked);

    updateUI();
}

vedioplayer::~vedioplayer()
{
    delete ui;
}


//设置视频播放路径
void vedioplayer::setVideoPath(const QString &path)
{
    player->setSource(QUrl::fromLocalFile(path));
    player->play();
    isPlaying = true;
    playButton->setIcon(QIcon(":/icon/pause.png")); // 切换为暂停图标
}

// 设置背景图片（可复用）
void vedioplayer::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowSize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}
// 更新按钮和标签文本，适配当前语言
void vedioplayer::updateUI() {

    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
}

// 位置变化时更新进度条
void vedioplayer::onPositionChanged(qint64 position)
{
    if (!progressSlider->isSliderDown()) { // 防止拖动时冲突
        progressSlider->setValue(position);
    }
}

// 视频时长变化时设置进度条范围
void vedioplayer::onDurationChanged(qint64 duration)
{
    progressSlider->setRange(0, duration);
}

// 拖动进度条时跳转播放位置
void vedioplayer::onSliderMoved(int position)
{
    player->setPosition(position);
}

// 播放/暂停按钮点击处理
void vedioplayer::onPlayButtonClicked()
{
    if (isPlaying) {
        player->pause();
        playButton->setIcon(QIcon(":/icon/play.png"));
    } else {
        player->play();
        playButton->setIcon(QIcon(":/icon/pause.png"));
    }
    isPlaying = !isPlaying;
}

void vedioplayer::on_pushButton_clicked()
{
    depositView *depositpage = new depositView();
    depositpage->show();
    this->close();
}


void vedioplayer::on_returnBtn_clicked()
{
    emit MySignal();
}

