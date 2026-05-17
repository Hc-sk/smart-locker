#ifndef VEDIOPLAYER_H
#define VEDIOPLAYER_H
#include <QMediaPlayer>
#include <QVideoWidget>
#include <QPushButton>
#include <QWidget>
#include <QSlider>

namespace Ui {
class vedioplayer;
}

class vedioplayer : public QWidget
{
    Q_OBJECT

public:
    explicit vedioplayer(QWidget *parent = nullptr);

    //设置视频路径
    void setVideoPath(const QString &path);

    //设置背景
    void setbackground(const QString & filename);

     void updateUI();
    ~vedioplayer();

private slots:

    //位置变化时更新进度条
    void onPositionChanged(qint64 position);

    //视频时长变化时候更新进度条
    void onDurationChanged(qint64 duration);

    //拖动进度条时跳转播放位置
    void onSliderMoved(int postition);

    //播放/暂停按钮点击处理
    void onPlayButtonClicked();

    void on_pushButton_clicked();

    void on_returnBtn_clicked();

private:
    Ui::vedioplayer *ui;

    //播放控件
    QMediaPlayer *player;

    //视频显示控件
    QVideoWidget *videoWidget;

    //滑动进度条
    QSlider *progressSlider;

    //播放/暂停按钮
    QPushButton *playButton;

    //是否正在播放
    bool isPlaying;
signals:

    //定义返回主界面信号
    void MySignal();

};

#endif // VEDIOPLAYER_H
