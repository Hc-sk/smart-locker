#include "report.h"
#include "ui_report.h"
#include <lockmanager.h>
#include <QPushButton>
#include <QMessageBox>
#include <QHeaderView>
#include <QDebug>
#include <emailconfigdialog.h>
#include <adminmenu.h>
#include <msgbox.h>

report::report(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::report)
{
    ui->setupUi(this);

    // 去除顶部默认标题栏
    setWindowFlags(Qt::FramelessWindowHint);

    // 监听语言切换信号，实现多语言动态更新
    connect(&LanguageManager::instance(), &LanguageManager::languageChanged,
            this, &report::updateUI);

    // 更新界面文本并加载操作日志
    updateUI();
    showOperationLog();

    // 设置背景图片
    setbackground(":/pic/background.png");
}

// 析构函数：释放UI资源
report::~report()
{
    delete ui;
}

// 显示所有操作日志到表格中
void report::showOperationLog()
{
    LockManager& manager = LockManager::instance();
    ui->tableWidget->clear(); // 清空现有内容

    // 设置表头
    QStringList headers;
    headers << LanguageManager::instance().tra("ID")
            << LanguageManager::instance().tra("timestamp")
            << LanguageManager::instance().tra("operation")
            << LanguageManager::instance().tra("locker_id")
            << LanguageManager::instance().tra("detail")
            << LanguageManager::instance().tra("action"); // 操作列（删除按钮）

    ui->tableWidget->setColumnCount(headers.size());
    ui->tableWidget->setHorizontalHeaderLabels(headers);

    // 获取所有操作记录
    QVector<OperationRecord> records = manager.getAllOperations();
    ui->tableWidget->setRowCount(records.size());

    // 遍历每条记录并填充表格
    for (int row = 0; row < records.size(); ++row) {
        const OperationRecord& record = records[row];

        // 填充常规文本数据
        ui->tableWidget->setItem(row, 0, new QTableWidgetItem(QString::number(record.id)));
        ui->tableWidget->setItem(row, 1, new QTableWidgetItem(record.timestamp.toString("yyyy-MM-dd HH:mm:ss")));
        ui->tableWidget->setItem(row, 2, new QTableWidgetItem(record.action));
        ui->tableWidget->setItem(row, 3, new QTableWidgetItem(QString::number(record.lockerId)));
        ui->tableWidget->setItem(row, 4, new QTableWidgetItem(record.details));

        // 创建“删除”按钮
        QPushButton* deleteButton = new QPushButton(LanguageManager::instance().tra("Delete"), this);
        deleteButton->setStyleSheet(
            "QPushButton {"
            "    background-color: #E74C3C;"
            "    color: white;"
            "    border: none;"
            "    border-radius: 4px;"
            "    padding: 6px 10px;"
            "    font-family: 'Microsoft YaHei', 'Segoe UI', sans-serif;"
            "    font-size: 12px;"
            "    font-weight: bold;"
            "}"
            "QPushButton:hover {"
            "    background-color: #CB4335;"
            "}"
            "QPushButton:pressed {"
            "    background-color: #B03A2E;"
            "}"
            );

        // 使用 QObject 的 property 存储 record ID，便于后续识别
        deleteButton->setProperty("recordId", record.id);

        // 连接点击信号到处理槽
        connect(deleteButton, &QPushButton::clicked, this, &report::onDeleteButtonClicked);

        // 将按钮嵌入表格单元格
        ui->tableWidget->setCellWidget(row, 5, deleteButton);
    }

    // 自动调整列宽，最后一列拉伸
    ui->tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->tableWidget->horizontalHeader()->setStretchLastSection(true);

    // 按时间倒序排列（最新记录在上）
    ui->tableWidget->sortItems(1, Qt::DescendingOrder);
}

// 槽函数：处理删除按钮点击事件
void report::onDeleteButtonClicked()
{
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    if (!button) {
        qWarning() << "无效的信号发送者，不是 QPushButton 类型";
        return;
    }

    bool ok;
    int recordId = button->property("recordId").toInt(&ok);
    if (!ok) {
        qWarning() << "无法获取有效的 recordId";
        return;
    }

    // 弹出确认对话框，防止误删
    msgbox *msg = new msgbox(this);
    QString iconPath = ":/icon/delete.png";
    msg->setstyle(LanguageManager::instance().tra("tips"),iconPath,LanguageManager::instance().tra("delete_confirm"));
    msg->show();

    connect(msg,&msgbox::closed,this,[this,recordId](){
    LockManager& lockerManager = LockManager::instance();
    if (lockerManager.deleteOperation(recordId)) {
        // 删除成功，刷新表格
        showOperationLog();
    }
    });

}

// 设置背景图片（可复用）
void report::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowSize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

// 更新界面文本（支持多语言切换）
void report::updateUI()
{
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));
    ui->loginform->setText(LanguageManager::instance().tra("loginfor"));
}

// 返回按钮点击事件：跳转回管理员页面
void report::on_returnBtn_clicked()
{
    adminMenu *adminmenuPage = new adminMenu();
    this->close();
    adminmenuPage->show();
}


