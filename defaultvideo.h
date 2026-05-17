#ifndef DEFAULTVIDEO_H
#define DEFAULTVIDEO_H

#include <QWidget>
#include <QMediaPlayer>
#include <QVideoWidget>

namespace Ui {
class defaultVideo;
}

class defaultVideo : public QWidget
{
    Q_OBJECT

public:
    explicit defaultVideo(QWidget *parent = nullptr);

    //设置视频播放路径
    void setVideoPath(const QString &path);

    //停止播放视频
    void stop();

    ~defaultVideo();

signals:
    //用户操作信号
    void userActivity();

protected:
     bool eventFilter(QObject *obj, QEvent *event) override;
private:
    Ui::defaultVideo *ui;

    //视频播放控件
    QMediaPlayer *m_player;

    //视频显示控件
    QVideoWidget *m_widget;
};

#endif // DEFAULTVIDEO_H
