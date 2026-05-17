#ifndef EMAILCONFIGDIALOG_H
#define EMAILCONFIGDIALOG_H
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include "lockmanager.h"

class EmailConfigDialog : public QDialog {
    Q_OBJECT
public:
    explicit EmailConfigDialog(LockManager *lockManager, QWidget *parent = nullptr);

private slots:

    //保存配置
    void saveConfig();

    //测试发送邮件
    void testEmail();

private:

    // 指向 LockManager 的指针，用于配置交互
    LockManager *m_lockManager;

    // 邮箱服务商下拉框（QQ、163、Gmail等）
    QComboBox *m_providerCombo;

    // SMTP服务器地址输入框
    QLineEdit *m_serverEdit;

    // 端口号输入框
    QSpinBox *m_portSpin;

    // 邮箱账号输入框
    QLineEdit *m_usernameEdit;

    // 授权码/密码输入框
    QLineEdit *m_passwordEdit;

    // 是否使用SSL加密
    QCheckBox *m_sslCheck;

    // 测试邮件接收地址输入框
    QLineEdit *m_testEmailEdit;
};
#endif // EMAILCONFIGDIALOG_H
