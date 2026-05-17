// agreementdialog.cpp
#include "agreementdialog.h"
#include <QVBoxLayout>
#include <QScrollBar>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QPainterPath>
#include <QGraphicsDropShadowEffect>


AgreementDialog::AgreementDialog(QWidget *parent)
    : QDialog(parent)
{
    // 去除标题栏，启用透明背景
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground); // 关键：启用透明背景
    setMinimumSize(600, 500);
    setModal(true);

    // 整体布局
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // 创建圆角内容面板
    QWidget *contentWidget = new QWidget(this);
    contentWidget->setObjectName("contentWidget");
    contentWidget->setStyleSheet(R"(
        #contentWidget {
            background-color: white;
            border-radius: 10px;
            border: none;
        }
    )");
    QVBoxLayout *contentLayout = new QVBoxLayout(contentWidget);
    contentLayout->setContentsMargins(15, 15, 15, 15);
    contentLayout->setSpacing(10);

    // 添加标题
    QLabel *titleLabel = new QLabel(LanguageManager::instance().tra("titleLabel"));
    titleLabel->setWordWrap(true);
    titleLabel->setStyleSheet(R"(
        font-size: 18px;
        font-weight: bold;
        color: #333;
        padding: 10px 0;
    )");
    contentLayout->addWidget(titleLabel);

    // 协议文本框
    m_textEdit = new QTextEdit(contentWidget);
    m_textEdit->setReadOnly(true);
    m_textEdit->setLineWrapMode(QTextEdit::WidgetWidth);
    m_textEdit->setPlainText(LanguageManager::instance().tra("aggreement"));
    m_textEdit->setStyleSheet(R"(
        QTextEdit {
            border: 1px solid #ddd;
            border-radius: 6px;
            padding: 10px;
            font-size: 13px;
            color: #555;
            background-color: #f9f9f9;
        }
    )");
    contentLayout->addWidget(m_textEdit);

    // ===== 继续按钮 =====
    m_acceptButton = new QPushButton(LanguageManager::instance().tra("continue"));
    m_acceptButton->setEnabled(false);
    m_acceptButton->setStyleSheet(R"(
        QPushButton {
            height: 40px;
            font-size: 15px;
            background-color: #409EFF;
            color: white;
            border: none;
            border-radius: 6px;
        }
        QPushButton:disabled {
            background-color: #ccc;
        }
    )");
    connect(m_acceptButton, &QPushButton::clicked, this, &QDialog::accept);
    contentLayout->addWidget(m_acceptButton);

    // 将内容面板加入主布局
    mainLayout->addWidget(contentWidget);

    // 监听滚动事件，判断用户是否已滑到底部
    connect(m_textEdit->verticalScrollBar(), &QScrollBar::valueChanged,
            this, &AgreementDialog::onScrollChanged);

}

// 滚动条变化时调用：检测是否已滑到底部
// 是 → 启用“继续”按钮；否则保持禁用
void AgreementDialog::onScrollChanged()
{
    QScrollBar *bar = m_textEdit->verticalScrollBar();
    // 判断当前滚动位置是否接近底部（-1 防止浮点精度误差）
    if (bar->value() >= bar->maximum() - 1) {
        m_isScrolledToBottom = true;
        m_acceptButton->setEnabled(true);
    }
}

