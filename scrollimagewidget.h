#ifndef SCROLLIMAGEWIDGET_H
#define SCROLLIMAGEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <vector>


class ScrollImageWidget : public QWidget
{
    Q_OBJECT

    struct ImageItem {

        //图片路径
        QString path;

        //对应的视频播放路径
        QString videopath;

    };

public:
    explicit ScrollImageWidget(QWidget *parent = nullptr);
    ~ScrollImageWidget();

    // 添加图片与对应视频路径
    void addImage(const QString &imagePath, const QString &videopath);

    // 开始轮播
    void start();

    // 设置按钮大小
    void setButtonSize(int size);

    // 设置切换动画时间
    void setSwitchTime(int timeMs);

    // 设置图片停留时间
    void setWaitingTime(int timeMs);

    //事件过滤器函数
    bool eventFilter(QObject *obj, QEvent *event);

signals:

    //发送点击的是第几张图片
    void imageClicked(int index);

    //直接发送视频路径
    void imageClicked(const QString &videoPath);

private:

    //初始化界面ui
    void initUi();

    //显示图片
    void showImage(int index);

    //若无图片显示默认图片
    void showDefaultImage();

    //点击跳转图片
    void switchToImage(int index);

    //轮播图片
    void switchToNext();

private:

    //声明QLabel对象
    QLabel* m_imageLabel;

    //底部按钮布局设置
    QHBoxLayout* m_buttonLayout;

    //存储图片
    std::vector<ImageItem*> m_images;

    //存储按钮
    std::vector<QPushButton*> m_buttons;

    //声明计时器用来轮播
    QTimer* m_timer;

    //当前显示图片索引
    int m_currentIndex = 0;

    //按钮大小
    int m_buttonSize = 20;

    // 切换动画时间(ms)
    int m_switchTime = 1000;

    // 图片停留时间(ms)
    int m_waitingTime = 8000;
};

#endif // SCROLLIMAGEWIDGET_H
