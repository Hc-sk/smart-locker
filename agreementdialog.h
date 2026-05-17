#ifndef AGREEMENTDIALOG_H
#define AGREEMENTDIALOG_H

#include <QDialog>
#include <languagemanager.h>

class QScrollArea;
class QTextEdit;
class QPushButton;
class QVBoxLayout;

class AgreementDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AgreementDialog(QWidget *parent = nullptr);

signals:
    // 协议同意信号
    void accepted();

private slots:

    //检测是否触底
    void onScrollChanged();

private:

    //声明协议文本对象
    QTextEdit *m_textEdit;

    //声明同意协议按钮
    QPushButton *m_acceptButton;

    //声明是否触底的不布尔类型
    bool m_isScrolledToBottom = false;

};

#endif // AGREEMENTDIALOG_H
