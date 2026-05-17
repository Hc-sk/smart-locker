#include "ScrollImageWidget.h"
#include <QTimer>
#include <QPainter>
#include <QEvent>

ScrollImageWidget::ScrollImageWidget(QWidget *parent)
    : QWidget(parent)
{
    // 初始化内部元素
    m_waitingTime = 5000; // 默认停留时间 5秒
    m_switchTime = 1000;  // 默认切换时间 1秒
    m_buttonSize = 20;    // 默认按钮大小

    // 初始化UI
    initUi();

    // 初始化定时器
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &ScrollImageWidget::switchToNext);
}

ScrollImageWidget::~ScrollImageWidget()
{
    // 清理图片资源
    for (auto image : m_images) {
        delete image;
    }
}

void ScrollImageWidget::addImage(const QString &imagePath, const QString &videoPath)
{
    // 创建图片对象
    ImageItem* item = new ImageItem;
    item->path = imagePath;
    item->videopath = videoPath;
    m_images.push_back(item);

    // 创建对应按钮
    QPushButton* btn = new QPushButton(this);
    btn->setFixedSize(m_buttonSize, m_buttonSize);
    btn->setCheckable(true);
    btn->setStyleSheet("QPushButton{border-image:url(:/icon/noselect.png);}\
                    QPushButton:checked{border-image:url(:/icon/select.png);}");
    m_buttons.push_back(btn);
    m_buttonLayout->addWidget(btn);

    // 连接按钮信号
    connect(btn, &QPushButton::clicked, [this, index = m_buttons.size()-1]() {
        switchToImage(index);
    });

    // 如果是第一张图片，立即显示
    if (m_images.size() == 1) {
        showImage(0);
    }
}

    //开始播放轮播图
void ScrollImageWidget::start()
{
    if (m_images.empty()) {
        showDefaultImage();
        return;
    }

    // 确保显示当前图片
    showImage(m_currentIndex);

    // 启动定时器
    if (m_images.size() > 1) {
        m_timer->start(m_waitingTime);
    }
}

//初始化ui
void ScrollImageWidget::initUi()
{
    // 创建图片标签
    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_imageLabel->setScaledContents(true);

    //安装事件过滤器捕获鼠标点击事件
    m_imageLabel->installEventFilter(this);

    // 创建主布局
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(m_imageLabel);

    // 创建按钮布局
    m_buttonLayout = new QHBoxLayout();
    m_buttonLayout->setAlignment(Qt::AlignCenter);
    mainLayout->addLayout(m_buttonLayout);
    setLayout(mainLayout);
}

//展示轮播图的图片
void ScrollImageWidget::showImage(int index)
{
    if (index < 0 || index >= static_cast<int>(m_images.size()))
        return;

    m_currentIndex = index;

    // 加载并显示图片
    QPixmap pixmap(m_images[index]->path);
    if (pixmap.isNull()) {
    // 如果图片加载失败，使用默认图片
        showDefaultImage();
    } else {
        m_imageLabel->setPixmap(pixmap);
    }

    // 更新按钮状态
    for (int i = 0; i < static_cast<int>(m_buttons.size()); ++i) {
        m_buttons[i]->setChecked(i == index);
    }
}

//若无图片展示默认图片
void ScrollImageWidget::showDefaultImage()
{
    // 创建简单的默认图片
    QPixmap pixmap(400, 300);
    pixmap.fill(QColor(240, 240, 240));

    QPainter painter(&pixmap);
    painter.setPen(Qt::darkGray);
    painter.setFont(QFont("Arial", 16));
    painter.drawText(pixmap.rect(), Qt::AlignCenter, "No Image Available");

    m_imageLabel->setPixmap(pixmap);
}

//切换轮播图
void ScrollImageWidget::switchToImage(int index)
{
    if (index < 0 || index >= static_cast<int>(m_images.size()))
        return;

    // 停止当前定时器
    m_timer->stop();

    // 显示新图片
    showImage(index);

    // 重新启动定时器（多图时才启动）
    if (m_images.size() > 1) {
        m_timer->start(m_waitingTime);
    }
}

    //自动切换轮播图
void ScrollImageWidget::switchToNext()
{
    int nextIndex = (m_currentIndex + 1) % m_images.size();
    switchToImage(nextIndex);
}

    //设置轮播图按钮
void ScrollImageWidget::setButtonSize(int size)
{
    m_buttonSize = size;
    for (auto button : m_buttons) {
        button->setFixedSize(size, size);
    }
}
    //设置轮播图切换时间
void ScrollImageWidget::setSwitchTime(int timeMs)
{
    m_switchTime = timeMs;
}

    //设置轮播图等待时间
void ScrollImageWidget::setWaitingTime(int timeMs)
{
    m_waitingTime = timeMs;
    if (m_timer->isActive()) {
        m_timer->start(m_waitingTime);
    }
}

bool ScrollImageWidget::eventFilter(QObject *obj, QEvent *event)
{
    if(obj == m_imageLabel && event->type() == QEvent::MouseButtonPress){

        //发出信号携带当前显示图片索引或对应的视频路径
        emit imageClicked(m_images[m_currentIndex]->videopath);
        return true;
    }
    return QWidget::eventFilter(obj, event);
}





