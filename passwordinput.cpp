#include "passwordinput.h"
#include "ui_passwordinput.h"
#include <QRegularExpressionValidator>
#include <QMouseEvent>
#include <mainwindow.h>
#include <QMessageBox>
#include <msgbox.h>

// 定义颜色列表：四种颜色循环用于8个按钮
const QStringList passwordInput::m_colorlist = {
    "#FF7F7F",  // 粉红
    "#FFFF33",  // 黄色
    "#00BBFF",  // 蓝色
    "#00FF00"   // 绿色
};

// 构造函数：初始化界面、连接信号槽、设置输入限制和键盘行为
passwordInput::passwordInput(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::passwordInput)
    , m_signalMapper(new QSignalMapper(this))
    , m_selectedColorID(-1)
{
    ui->setupUi(this);

    //去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    currentPage = 0;
    currentPage_1 = 1;

    // 默认显示第一页（主页面）
    ui->stackedWidget->setCurrentIndex(currentPage);
    ui->stackedWidget_2->setCurrentIndex(currentPage_1);

    // 初始状态：确认按钮禁用
    ui->confirmBtn->setEnabled(false);

    //在邮箱lineEdit上显示提示信息
    ui->emailInput->setPlaceholderText(LanguageManager::instance().tra("emaillimit"));

    // 创建付款页面
    payPage = new payView();


    // 监听语言变化信号，实现多语言动态切换
    connect(&LanguageManager::instance(), &LanguageManager::languageChanged,
            this, &passwordInput::updateUI);

    // 初始化界面文本
    updateUI();

    // 连接颜色按钮点击信号到处理槽
    connect(m_signalMapper, SIGNAL(mappedInt(int)), this, SLOT(onLockerButtonClicked(int)));

    // 处理付款页面返回信号
    connect(payPage, &payView::Mysginal, this, &passwordInput::dealpayView);

    // 将8个颜色按钮连接到信号映射器
    for (int i = 1; i <= 8; ++i) {
        QString btnName = QString("Btn%1").arg(i);
        QPushButton *btn = findChild<QPushButton*>(btnName);
        if (btn) {
            m_signalMapper->setMapping(btn, i);
            connect(btn, &QPushButton::clicked,
                    m_signalMapper, static_cast<void(QSignalMapper::*)()>(&QSignalMapper::map));
        }
    }

    // 限制生日输入框：仅允许8位数字
    QRegularExpression regExp_1("\\d{8}");
    QRegularExpressionValidator *validator_1 = new QRegularExpressionValidator(regExp_1, ui->birthEdit);
    ui->birthEdit->setValidator(validator_1);
    ui->birthEdit->setMaxLength(8);

    // 限制手机号输入框：仅允许6位数字
    QRegularExpression regExp_2("\\d{6}");
    QRegularExpressionValidator *validator_2 = new QRegularExpressionValidator(regExp_2, ui->numberEdit);
    ui->numberEdit->setValidator(validator_2);
    ui->numberEdit->setMaxLength(6);

    // 实时检测输入框内容，控制确认按钮是否启用（需颜色+有效输入）
    connect(ui->birthEdit, &QLineEdit::textChanged, [this](const QString &text) {
        ui->confirmBtn->setEnabled(m_selectedColorID != -1 && text.length() == 8);
    });

    connect(ui->numberEdit, &QLineEdit::textChanged, [this](const QString &text) {
        ui->confirmBtn->setEnabled(m_selectedColorID != -1 && text.length() == 6);
    });

    // 显示并初始化颜色按钮
    showColorBtn();

    // 设置背景图片
    setbackground(":/pic/background.png");

    // 在构造函数中，连接按钮之前添加：
    QList<QPushButton*> keyboardButtons = this->findChildren<QPushButton*>();
    foreach (QPushButton* btn, keyboardButtons) {
        if (btn->objectName().startsWith("btn") ||
            btn->objectName().startsWith("Btn") ||
            btn->objectName() == "btnC" ||
            btn->objectName() == "btnB" ||
            btn->objectName() == "BtnDot" ||
            btn->objectName() == "BtnUnderLine") {
            btn->setFocusPolicy(Qt::NoFocus);
        }
    }

    // 数字按钮连接
    for (int i = 0; i <= 9; ++i) {
        QString buttonName = QString("btn%1").arg(i);
        QPushButton *numBtn = findChild<QPushButton*>(buttonName);
        if (numBtn) {
            connect(numBtn, &QPushButton::clicked, this, [this, i]() {
                handleInputAndRestoreFocus(QString::number(i));
            });
        }
    }

    // 字母按钮连接
    for (char ch = 'a'; ch <= 'z'; ++ch) {
        QString btnName = QString("Btn%1").arg(QString(ch));
        QPushButton *letterBtn = findChild<QPushButton*>(btnName);

        if (letterBtn) {
            connect(letterBtn, &QPushButton::clicked, this, [this, ch]() {
            handleInputAndRestoreFocus(QString(ch));
            });
        }
    }

    // 设置enter按钮图标
    QIcon icon2;
    icon2.addFile(":/icon/enter.png");
    ui->BtnEnter->setIcon(icon2);
    ui->BtnEnter->setIconSize(QSize(25, 25));

    // 设置回撤按钮图标
    QIcon icon1;
    icon1.addFile(":/icon/backspace.png");
    ui->btnB->setIcon(icon1);
    ui->btnB->setIconSize(QSize(25, 25));

    //设置下滑线图标
    QIcon icon3;
    icon3.addFile(":/icon/low.png");
    ui->BtnUnderLine->setIcon(icon3);
    ui->BtnUnderLine->setIconSize(QSize(18,18));

    // 特殊字符按钮连接
    connect(ui->BtnEnter, &QPushButton::clicked, this, &passwordInput::handleConfirmBtn);

    connect(ui->BtnUnderLine, &QPushButton::clicked, this, [this]() {
        handleInputAndRestoreFocus("_");
    });

    // 清除按钮（C）
    connect(ui->btnC, &QPushButton::clicked, this, [this]() {
        if (ui->birthEdit->hasFocus()) {
            ui->birthEdit->clear();
            ui->birthEdit->setFocus();
        }
        else if (ui->numberEdit->hasFocus()) {
            ui->numberEdit->clear();
            ui->numberEdit->setFocus();
        }
        else if (ui->emailInput->hasFocus()) {
            ui->emailInput->clear();
            ui->emailInput->setFocus();
        }
    });

    // 退格按钮（B）
    connect(ui->btnB, &QPushButton::clicked, this, [this]() {
        if (ui->birthEdit->hasFocus()) {
            QString currentText = ui->birthEdit->text();
            if (!currentText.isEmpty()) {
                currentText.chop(1);
                ui->birthEdit->setText(currentText);
            }
            ui->birthEdit->setFocus();
        }
        else if (ui->numberEdit->hasFocus()) {
            QString currentText = ui->numberEdit->text();
            if (!currentText.isEmpty()) {
                currentText.chop(1);
                ui->numberEdit->setText(currentText);
            }
            ui->numberEdit->setFocus();
        }
        else if (ui->emailInput->hasFocus()) {
            QString currentText = ui->emailInput->text();
            if (!currentText.isEmpty()) {
                currentText.chop(1);
                ui->emailInput->setText(currentText);
            }
            ui->emailInput->setFocus();
        }
    });

    // 在构造函数中添加邮箱完整拼接与校验逻辑
    auto updateEmailAndValidate = [this]() {
        QString username = ui->emailInput->text().trimmed();
        QString domain = ui->emailBox->currentText();
        QString fullEmail = username + domain;

        // 邮箱格式校验
        QRegularExpression emailRegex(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
        isEmail = emailRegex.match(fullEmail).hasMatch();
    };

    // 监听用户名输入变化
    connect(ui->emailInput, &QLineEdit::textChanged, updateEmailAndValidate);

    // 监听域名选择变化
    connect(ui->emailBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            updateEmailAndValidate);
}

// 析构函数：释放资源
passwordInput::~passwordInput()
{
    delete ui;
}

//解决确定按钮使能
void passwordInput::handleConfirmBtn(){
    if(isEmail && isInput){
        currentPage_1 = 0;
        ui->stackedWidget_2->setCurrentIndex(currentPage_1);
        ui->confirmBtn->setEnabled(true);
    }
}

// 处理付款页面返回信号：关闭付款页，显示当前页
void passwordInput::dealpayView()
{
    payPage->close();
    this->show();
}

// 显示所有颜色按钮并设置初始颜色样式
void passwordInput::showColorBtn()
{
    for (int i = 0; i < 8; ++i) {
        QString btnName = QString("Btn%1").arg(i + 1);
        QPushButton *btn = findChild<QPushButton*>(btnName);
        if (btn) {
            initcolorBtn(btn, m_colorlist[i % 4]);
        }
    }
}

// 初始化单个颜色按钮的样式
void passwordInput::initcolorBtn(QPushButton *btn, QString color)
{
    btn->setStyleSheet(QString("QPushButton { background-color: %1; width: 30px; height: 30px; }").arg(color));
    btn->setFixedSize(30, 30);
}

// 设置窗口背景图
void passwordInput::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowSize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

// 更新界面文本（支持中英文切换）
void passwordInput::updateUI()
{
    ui->passwordLabel->setText(LanguageManager::instance().tra("passwordLabel"));
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->birthcolour->setText(LanguageManager::instance().tra("birthcolour"));
    ui->numbercolour->setText(LanguageManager::instance().tra("numbercolour"));
    ui->birthlabel->setText(LanguageManager::instance().tra("birthlabel"));
    ui->choosecolor->setText(LanguageManager::instance().tra("choosecolor"));
    ui->numberlabel->setText(LanguageManager::instance().tra("numberlabel"));
    ui->choosecolo->setText(LanguageManager::instance().tra("choosecolor"));
    ui->confirmBtn->setText(LanguageManager::instance().tra("confirm"));
    ui->emaillabel->setText(LanguageManager::instance().tra("emailpls"));
}

// 设置当前操作的柜子ID
void passwordInput::setLockerID(int lockerID)
{
    my_lockerID = lockerID;
}

//修改光标问题
void passwordInput::handleInputAndRestoreFocus(QString textToAdd){
    if (ui->birthEdit->hasFocus()) {
        ui->birthEdit->setText(ui->birthEdit->text() + textToAdd);
        ui->birthEdit->setFocus();
    }
    else if (ui->numberEdit->hasFocus()) {
        ui->numberEdit->setText(ui->numberEdit->text() + textToAdd);
        ui->numberEdit->setFocus();
    }
    else if (ui->emailInput->hasFocus()) {
        ui->emailInput->setText(ui->emailInput->text() + textToAdd);
        ui->emailInput->setFocus();
    }

}

// 颜色按钮被点击时的处理逻辑
void passwordInput::onLockerButtonClicked(int colorID)
{
    if (m_selectedColorID == colorID) {
        // 若点击的是已选中的按钮，则取消选择
        clearColorSelection();
    } else {
        // 否则设置为新选择
        setColorSelected(colorID);
    }
}

// 设置某个颜色按钮为选中状态（带边框高亮）
void passwordInput::setColorSelected(int colorID)
{
    // 先清除之前的选择
    if (m_selectedColorID != -1) {
        clearColorSelection();
    }

    m_selectedColorID = colorID;

    QPushButton *btn = findChild<QPushButton*>(QString("Btn%1").arg(colorID));
    if (btn) {
        QString originalColor = m_colorlist[(colorID - 1) % 4];
        btn->setStyleSheet(QString(R"(
            QPushButton {
                background-color: %1;
                border: 2px solid gray;
                border-radius: 4px;
            }
        )").arg(originalColor));
    }

    // 检查当前页面输入是否完整
    isInput = false;
    if (currentPage == 1) {
        isInput = (ui->birthEdit->text().length() == 8);
    } else if (currentPage == 2) {
        isInput = (ui->numberEdit->text().length() == 6);
    }
}

// 清除颜色按钮的选中状态
void passwordInput::clearColorSelection()
{
    QPushButton *btn = findChild<QPushButton*>(QString("Btn%1").arg(m_selectedColorID));
    if (btn) {
        // 根据ID还原原始颜色
        if (m_selectedColorID == 1 || m_selectedColorID == 5) {
            btn->setStyleSheet("background-color: #FF7F7F");
        } else if (m_selectedColorID == 2 || m_selectedColorID == 6) {
            btn->setStyleSheet("background-color: #FFFF33");
        } else if (m_selectedColorID == 3 || m_selectedColorID == 7) {
            btn->setStyleSheet("background-color: #00BBFF");
        } else if (m_selectedColorID == 4 || m_selectedColorID == 8) {
            btn->setStyleSheet("background-color: #00FF00");
        }
    }
    m_selectedColorID = -1;
    ui->confirmBtn->setEnabled(false);
}

// 点击返回按钮：发出返回信号并重置页面
void passwordInput::on_returnBtn_clicked()
{
    emit Mysignal();
    currentPage = 0;
    ui->stackedWidget->setCurrentIndex(currentPage);
}

// 点击“生日取件”按钮：跳转到生日输入页面
void passwordInput::on_birthcolour_clicked()
{
    currentPage = 1;
    ui->stackedWidget->setCurrentIndex(currentPage);

    currentPage_1 = 1;
    ui->stackedWidget_2->setCurrentIndex(currentPage_1);

    //确保焦点在输入框
    ui->birthEdit->setFocus();
}

// 点击“手机号取件”按钮：跳转到手机输入页面
void passwordInput::on_numbercolour_clicked()
{
    currentPage = 2;
    ui->stackedWidget->setCurrentIndex(currentPage);

    currentPage_1 = 1;
    ui->stackedWidget_2->setCurrentIndex(currentPage_1);

    //确保焦点在输入框
    ui->numberEdit->setFocus();
}

// 点击确认按钮：生成密码并跳转到付款页面
void passwordInput::on_confirmBtn_clicked()
{
    QString emailaddress = ui->emailInput->text() + ui->emailBox->currentText();
    payPage->setLockerIdAddress(emailaddress);
    LockManager &lockerManager = LockManager::instance();
    if (currentPage == 1) {
        // 生日方式取件
        QString birthday = ui->birthEdit->text();
        QString colorId = QString::number(m_selectedColorID);
        QString password = birthday + colorId;

        if(!lockerManager.isPasswordInDatabase(password)){
            payPage->setLockeID(my_lockerID);
            payPage->setLockerPassword(password);

            this->close();
            payPage->show();
        } else {

            //使用自定义消息框
            msgbox *msg = new msgbox(this);

            QString iconPath = ":/icon/passwordfail.png";
            msg->setstyle(LanguageManager::instance().tra("tips"),iconPath,LanguageManager::instance().tra("passwordrep"));
            msg->show();

            connect(msg,&msgbox::closed,this,[this](){
                ui->stackedWidget_2->setCurrentIndex(1);
            });
        }


    } else if (currentPage == 2) {
        // 手机号方式取件
        QString number = ui->numberEdit->text();
        QString colorId = QString::number(m_selectedColorID % 4);  // 取模得到颜色编号 0-3
        QString password = number + colorId;

        if(!lockerManager.isPasswordInDatabase(password)){
            payPage->setLockeID(my_lockerID);
            payPage->setLockerPassword(password);

            this->close();
            payPage->show();
        }else{

            //使用自定义消息框
            msgbox *msg = new msgbox(this);

            QString iconPath = ":/icon/passwordfail.png";
            msg->setstyle(LanguageManager::instance().tra("tips"),iconPath,LanguageManager::instance().tra("passwordrep"));
            msg->show();

            connect(msg,&msgbox::closed,this,[this](){
                ui->stackedWidget_2->setCurrentIndex(1);
            });
        }
    }
}
