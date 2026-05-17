// emailconfigdialog.cpp
#include "emailconfigdialog.h"
#include <QMessageBox>
#include <QSettings>
#include <languagemanager.h>
#include <msgbox.h>

EmailConfigDialog::EmailConfigDialog(LockManager *lockManager, QWidget *parent)
    : QDialog(parent), m_lockManager(lockManager)
{
    setWindowTitle(LanguageManager::instance().tra("emailsetting"));
    setMinimumSize(800, 600);

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint | Qt::Dialog);

    QFormLayout *layout = new QFormLayout(this);


    // 邮箱服务提供商选择
    m_providerCombo = new QComboBox(this);
    m_providerCombo->addItem(LanguageManager::instance().tra("qqemail"), "smtp.qq.com");
    m_providerCombo->addItem(LanguageManager::instance().tra("163email"), "smtp.163.com");
    m_providerCombo->addItem("Gmail", "smtp.gmail.com");
    m_providerCombo->addItem("Outlook", "smtp.office365.com");
    layout->addRow(LanguageManager::instance().tra("mailsever"), m_providerCombo);

    // SMTP服务器
    m_serverEdit = new QLineEdit(this);
    layout->addRow(LanguageManager::instance().tra("SMTPsever"), m_serverEdit);

    // 端口
    m_portSpin = new QSpinBox(this);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(465);
    layout->addRow(LanguageManager::instance().tra("Port"), m_portSpin);

    // 用户名
    m_usernameEdit = new QLineEdit(this);
    layout->addRow(LanguageManager::instance().tra("emailname"), m_usernameEdit);

    // 密码
    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    layout->addRow(LanguageManager::instance().tra("code"), m_passwordEdit);

    // SSL加密
    m_sslCheck = new QCheckBox(LanguageManager::instance().tra("useSSl"), this);
    m_sslCheck->setChecked(true);
    layout->addRow(m_sslCheck);

    // 测试部分
    layout->addRow(new QLabel(LanguageManager::instance().tra("testconfi"), this));
    m_testEmailEdit = new QLineEdit(this);
    layout->addRow(LanguageManager::instance().tra("testaddress"), m_testEmailEdit);

    QPushButton *testButton = new QPushButton(LanguageManager::instance().tra("sendemail"), this);
    layout->addRow(testButton);

    // 按钮
    QPushButton *saveButton = new QPushButton(LanguageManager::instance().tra("saveconfi"), this);
    QPushButton *cancelButton = new QPushButton(LanguageManager::instance().tra("cancel"), this);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(saveButton);
    buttonLayout->addWidget(cancelButton);
    layout->addRow(buttonLayout);

    //添加样式
    this->setStyleSheet(R"(
    QDialog {
        background: white
    }
    QLineEdit {
        border: 1px solid #cccccc;
        border-radius: 4px;
        padding: 2px 4px;
    }
    QSpinBox {
        border: 1px solid #cccccc;
        border-radius: 4px;
        padding: 0px 4px;
    }
    QPushButton {
        background-color: #0078D7;
        color: white;
        border: none;
        border-radius: 4px;
        padding: 6px 12px;
    }
    QPushButton:hover {
        background-color: #005A9E;
    }
)");

    // 连接信号
    connect(m_providerCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int index) {
        if (index < 3) { // QQ、163、Gmail
            m_serverEdit->setText(m_providerCombo->currentData().toString());
            m_serverEdit->setEnabled(false);
        } else {
            m_serverEdit->setEnabled(true);
        }
    });

    connect(testButton, &QPushButton::clicked, this, &EmailConfigDialog::testEmail);
    connect(saveButton, &QPushButton::clicked, this, &EmailConfigDialog::saveConfig);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    // 加载当前配置
    LockManager::EmailConfig config = m_lockManager->emailConfig();
    if (!config.smtpServer.isEmpty()) {
        // 先设 m_serverEdit
        m_serverEdit->setText(config.smtpServer);
        m_serverEdit->setEnabled(true);

        int index = m_providerCombo->findData(config.smtpServer);
        if (index != -1) {
            m_providerCombo->setCurrentIndex(index); // 触发信号，重新设一次（无害）
        } else {
            m_providerCombo->setCurrentIndex(0); // 选“请选择”
        }
        m_portSpin->setValue(config.smtpPort);
        m_usernameEdit->setText(config.username);
        m_passwordEdit->setText(config.password);
        m_sslCheck->setChecked(config.useSSL);
    }
}

//保存邮箱信息配置
void EmailConfigDialog::saveConfig() {

    // 验证输入（可选）
    if (m_serverEdit->text().trimmed().isEmpty()) {
        msgbox *msg = new msgbox(this);
        QString iconPath = ":icon/fail.png";
        msg->setstyle(LanguageManager::instance().tra("savefail"),iconPath,LanguageManager::instance().tra("smtpreason"));
        msg->show();
        return;
    }

    // 构造配置对象
    LockManager::EmailConfig config;
    config.smtpServer = m_serverEdit->text();
    config.smtpPort = m_portSpin->value();
    config.username = m_usernameEdit->text();
    config.password = m_passwordEdit->text();
    config.useSSL = m_sslCheck->isChecked();

    // 1. 保存到内存（你已有）
    m_lockManager->setEmailConfig(config);

    // 2. 保存到本地文件
    QSettings settings("MyCompany", "LockerSystem"); // 会生成 LockerSystem.ini
    settings.beginGroup("EmailConfig");
    settings.setValue("smtpServer", config.smtpServer);
    settings.setValue("smtpPort", config.smtpPort);
    settings.setValue("username", config.username);
    settings.setValue("password", config.password);
    settings.setValue("useSSL", config.useSSL);
    settings.endGroup();

    msgbox *msg = new msgbox(this);
    QString iconPath = ":/icon/success_1.png";
    msg->setstyle(LanguageManager::instance().tra("success"),iconPath,LanguageManager::instance().tra("saveinfor"));
    msg->show();

}

void EmailConfigDialog::testEmail() {
    QString testEmail = m_testEmailEdit->text();
    if (testEmail.isEmpty()) {
        msgbox *msg = new msgbox(this);
        QString iconPath = ":icon/fail.png";
        msg->setstyle(LanguageManager::instance().tra("testfail"),iconPath,LanguageManager::instance().tra("inputreason"));
        return;
    }

    LockManager::EmailConfig config;
    config.smtpServer = m_serverEdit->text();
    config.smtpPort = m_portSpin->value();
    config.username = m_usernameEdit->text();
    config.password = m_passwordEdit->text();
    config.useSSL = m_sslCheck->isChecked();

    m_lockManager->setEmailConfig(config);

    if (m_lockManager->sendTestEmail(testEmail)) {
        msgbox *msg = new msgbox(this);
        QString iconPath = ":/icon/success_1.png";
        msg->setstyle(LanguageManager::instance().tra("testsuccess"),iconPath,LanguageManager::instance().tra("successinfor"));
        msg->show();
    } else {
        msgbox *msg = new msgbox(this);
        QString iconPath = ":/icon/fail.png";
        msg->setstyle(LanguageManager::instance().tra("testfail"),iconPath,LanguageManager::instance().tra("failinfor"));
        msg->show();
    }
}
