#include "lockmanager.h"
#include <QHostInfo>
#include <QSettings>
using ::SizeUsage;
using ::SizeRevenue;
using ::ReportPeriod;   // 如果你也想简化 period 的写法

// 构造函数：初始化数据库连接
LockManager::LockManager(QObject *parent) : QObject(parent)
{
    QSettings settings("MyCompany", "LockerSystem");
    settings.beginGroup("EmailConfig");
    if (settings.contains("smtpServer")) {
        m_emailConfig.smtpServer = settings.value("smtpServer").toString();
        m_emailConfig.smtpPort = settings.value("smtpPort").toInt();
        m_emailConfig.username = settings.value("username").toString();
        m_emailConfig.password = settings.value("password").toString();
        m_emailConfig.useSSL = settings.value("useSSL").toBool();
    }
    settings.endGroup();
    // 创建定时器，每2分钟检查一次超时柜子
    m_checkTimer = new QTimer(this);
    connect(m_checkTimer, &QTimer::timeout, this, &LockManager::checkExpiringLockers);
    m_checkTimer->start(2 * 60 * 1000); // 2分钟
}

// 析构函数：关闭数据库连接并清理资源
LockManager::~LockManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
    QSqlDatabase::removeDatabase("locker_connection");
}

//检查即将超时的柜子
void LockManager::checkExpiringLockers(){
    qDebug()<<"进入检测";
    const int WARNING_HOURS = 1; // 提前1小时提醒
    const int MAX_HOURS = 24;    // 最大存储时间24小时

    QSqlQuery query(m_db);
    query.prepare(
        "SELECT locker_id, email, store_time, last_reminder "
        "FROM lockers "
        "WHERE status = 'occpuied' AND email IS NOT NULL"
        );

    if (!query.exec()) {
        qWarning() << "查询超时柜子失败:" << query.lastError();
        qDebug()<<"查询柜子超时";
        return;
    }

    QDateTime now = QDateTime::currentDateTime();

    while (query.next()) {
        qDebug()<<"开始检测是否有超时柜子";
        int lockerId = query.value(0).toInt();
        QString email = query.value(1).toString();
        QDateTime storeTime = query.value(2).toDateTime();
        QDateTime lastReminder = query.value(3).toDateTime();

        qint64 hoursStored = storeTime.secsTo(now) / 3600;
        qint64 hoursSinceLastReminder = lastReminder.isValid() ?
                                            lastReminder.secsTo(now) / 3600 : MAX_HOURS;

        // 检查是否即将超时且6小时内未发送过提醒
        if (hoursStored >= (MAX_HOURS - WARNING_HOURS) &&
            hoursStored < MAX_HOURS &&
            hoursSinceLastReminder >= 6) {

            qDebug()<<"有即将超时的柜子";
            if (sendReminderEmail(lockerId, email)) {
                qInfo() << "已发送超时提醒邮件给柜号" << lockerId;
            } else {
                qWarning() << "发送超时提醒邮件给柜号" << lockerId << "失败";
            }
        }
    }
}

// 设置邮件配置
void LockManager::setEmailConfig(const EmailConfig &config) {
    m_emailConfig = config;
}

// 获取邮件配置
LockManager::EmailConfig LockManager::emailConfig() const {
    return m_emailConfig;
}

// 发送提醒邮件
bool LockManager::sendReminderEmail(int lockerId, const QString &recipient) {
    if (!m_emailConfig.isValid()) {
        qWarning() << "邮件配置不完整，无法发送提醒";
        return false;
    }

    QSslSocket *socket = new QSslSocket(this);

    // 连接服务器
    socket->connectToHostEncrypted(m_emailConfig.smtpServer, m_emailConfig.smtpPort);
    if (!socket->waitForConnected(3000)) {
        qWarning() << "连接SMTP服务器失败:" << socket->errorString();
        delete socket;
        return false;
    }
    if (!socket->waitForEncrypted(3000)) {
        qWarning() << "SSL握手失败:" << socket->errorString();
        delete socket;
        return false;
    }

    // 等待服务器欢迎消息
    if (!waitForResponse(socket, "220")) {
        qWarning() << "未收到服务器初始响应";
        socket->disconnectFromHost();
        delete socket;
        return false;
    }

    // SMTP协议交互
    sendCommand(socket, QString("EHLO %1").arg(QHostInfo::localHostName()));
    if (!waitForResponse(socket, "250")) return false;

    // 登录认证
    sendCommand(socket, "AUTH LOGIN");
    if (!waitForResponse(socket, "334")) return false;

    sendCommand(socket, QByteArray().append(m_emailConfig.username.toUtf8()).toBase64());
    if (!waitForResponse(socket, "334")) return false;

    sendCommand(socket, QByteArray().append(m_emailConfig.password.toUtf8()).toBase64());
    if (!waitForResponse(socket, "235")) return false;

    // 设置发件人
    sendCommand(socket, QString("MAIL FROM: <%1>").arg(m_emailConfig.username));
    if (!waitForResponse(socket, "250")) return false;

    // 设置收件人
    sendCommand(socket, QString("RCPT TO: <%1>").arg(recipient));
    if (!waitForResponse(socket, "250")) return false;

    // 发送邮件内容
    sendCommand(socket, "DATA");
    if (!waitForResponse(socket, "354")) return false;

    // 构建邮件内容
    QString subject = QString("储物柜超时提醒 - 柜号(Locker Timeout Reminder - Cabinet number) - %1").arg(lockerId);
    QString body = QString(
                       "尊敬的客户：\r\n"
                       "您的储物柜（编号：%1）即将超时！\r\n"
                       "存储时间：%2\r\n"
                       "当前已存储：%3小时\r\n"
                       "请及时处理，避免超时产生额外费用。\r\n"
                       "\r\n"
                       "感谢使用我们的储物柜服务！\r\n"
                       "储物柜管理系统\r\n"
                       "\r\n"  // 中英文之间空一行，更清晰
                       "Dear Customer:\r\n"
                       "Your locker (ID: %1) is about to expire!\r\n"
                       "Storage time: %2\r\n"
                       "Current storage duration: %3 hours\r\n"
                       "Please handle it promptly to avoid additional fees due to overtime.\r\n"
                       "\r\n"
                       "Thank you for using our locker service!\r\n"
                       "Locker Management System\r\n"
                       ).arg(lockerId)
                       .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"))
                       .arg(getLockerlasttime(lockerId));
    QString emailData = QString(
                            "From: \"%1\" <%2>\r\n"
                            "To: <%3>\r\n"
                            "Subject: =?UTF-8?B?%4?=\r\n"
                            "MIME-Version: 1.0\r\n"
                            "Content-Type: text/plain; charset=utf-8\r\n"
                            "Content-Transfer-Encoding: base64\r\n"
                            "\r\n"
                            "%5\r\n"
                            ".\r\n"
                            ).arg(m_emailConfig.senderName)
                            .arg(m_emailConfig.username)
                            .arg(recipient)
                            .arg(QString(QByteArray().append(subject.toUtf8()).toBase64()))
                            .arg(QString(QByteArray().append(body.toUtf8()).toBase64()));

    socket->write(emailData.toUtf8());
    socket->waitForBytesWritten();

    // 检查邮件是否被接受
    if (!waitForResponse(socket, "250")) {
        qWarning() << "邮件发送失败";
        socket->disconnectFromHost();
        delete socket;
        return false;
    }

    // 退出
    sendCommand(socket, "QUIT");
    waitForResponse(socket, "221", 1000);

    socket->disconnectFromHost();
    delete socket;

    // 更新最后提醒时间
    QSqlQuery q(m_db);
    q.prepare("UPDATE lockers SET last_reminder = datetime('now','localtime') "
              "WHERE locker_id = ?");
    q.addBindValue(lockerId);
    if (!q.exec()) {
        qWarning() << "更新最后提醒时间失败:" << q.lastError().text();
    }

    // 记录操作日志
    logOperation("email_sent", lockerId, QString("Send timeout email to %1").arg(recipient));

    return true;
}

// 发送测试邮件
bool LockManager::sendTestEmail(const QString &recipient) {
    return sendReminderEmail(0, recipient); // 使用0作为测试柜号
}

// 辅助函数：发送SMTP命令
void LockManager::sendCommand(QSslSocket *socket, const QString &command) {
    socket->write((command + "\r\n").toUtf8());
    socket->waitForBytesWritten();
    qDebug() << "C:" << command;
}

// 辅助函数：等待响应
bool LockManager::waitForResponse(QSslSocket *socket, const QString &expectedResponse, int timeout) {
    while (socket->waitForReadyRead(timeout)) {
        QString response = QString::fromUtf8(socket->readAll());
        qDebug() << "S:" << response.trimmed();

        // 检查是否以预期响应码开头
        if (response.startsWith(expectedResponse)) {
            return true;
        }

        // 检查错误响应
        if (response.startsWith("4") || response.startsWith("5")) {
            qWarning() << "SMTP错误:" << response.trimmed();
            return false;
        }
    }
    qWarning() << "等待响应超时";
    return false;
}

// 删除指定ID的操作日志记录
// @param recordId 日志记录ID
// @return 是否删除成功
bool LockManager::deleteOperation(int recordId)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM operations WHERE id = ?");
    query.addBindValue(recordId);
    return query.exec();
}

// 初始化数据库和柜子表
// 创建表、插入指定数量的柜子（ID从1开始）
// @param lockercount 柜子总数
// @return 是否初始化成功
bool LockManager::initcheckroom(int lockercount)
{
    // 检查数据库是否已打开
    if (m_db.isOpen()) {
        return true;
    }

    // 检查 SQLite 驱动
    if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
        qCritical() << "SQLite驱动不可用!";
        qDebug() << "可用驱动:" << QSqlDatabase::drivers();
        return false;
    }


    // 使用唯一连接名
    if (QSqlDatabase::contains("locker_connection")) {
        m_db = QSqlDatabase::database("locker_connection");
        if (!m_db.isOpen() && !m_db.open()) {
            qWarning() << "无法重新打开数据库:" << m_db.lastError().text();
            return false;
        }
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", "locker_connection");
        m_db.setDatabaseName(QDir::currentPath() + "/lockers.db");
        qDebug() << "数据库路径:" << m_db.databaseName();

        if (!m_db.open()) {
            qWarning() << "无法打开数据库:" << m_db.lastError().text();
            return false;
        }
    }

    // 创建柜子表
    QSqlQuery query(m_db);
    // 在lockers表中添加新字段（修改initcheckroom函数）
    if(!query.exec("CREATE TABLE IF NOT EXISTS lockers ("
                    "locker_id INTEGER PRIMARY KEY, "
                    "status TEXT NOT NULL DEFAULT 'free', "
                    "password TEXT UNIQUE, "
                    "store_time DATETIME, "
                    "size TEXT, "
                    "email TEXT, "
                    "money INTEGER DEFAULT 0, "
                    "count INTEGER DEFAULT 0, "
                    "last_reminder)")) {   // 新增：最后提醒时间
        qWarning() << "创建表失败:" << query.lastError().text();
        return false;
    }

    // 创建操作日志表
    if (!query.exec("CREATE TABLE IF NOT EXISTS operations ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                    "timestamp DATETIME, "
                    "action TEXT, "
                    "locker_id INTEGER, "
                    "details TEXT)")) {
        qWarning() << "创建操作日志表失败:" << query.lastError().text();
        return false;


    }
    if (!query.exec("CREATE TABLE IF NOT EXISTS locker_usage_stats ("
                    "stat_id INTEGER PRIMARY KEY AUTOINCREMENT, "
                    "size TEXT NOT NULL CHECK(size IN ('small', 'medium', 'big', 'huge')), "
                    "stat_month DATE NOT NULL, "                     // 如 '2026-03-01'
                    "usage_count INTEGER DEFAULT 0, "                // 该月租用次数（或唯一用户数）
                    "total_revenue REAL DEFAULT 0.0, "               // 该月总收入（建议用 REAL 而非 INTEGER）
                    "created_at DATETIME DEFAULT CURRENT_TIMESTAMP, "
                    "updated_at DATETIME DEFAULT CURRENT_TIMESTAMP, "
                    "UNIQUE(size, stat_month)"                       // 防止重复月份
                    ")")) {
        qWarning() << "创建 locker_usage_stats 表失败:" << query.lastError().text();
        return false;
    }

    // 初始化柜子数据（ID从1到lockercount）
    my_lockerIds.clear();
    for (int i = 1; i <= lockercount; ++i) {
        query.prepare("INSERT OR IGNORE INTO lockers (locker_id) VALUES (?)");
        query.addBindValue(i);
        if (query.exec()) {
            my_lockerIds.append(i);
        } else {
            qWarning() << "插入柜子失败:" << query.lastError().text();
        }
    }

    qDebug() << "数据库初始化成功，柜子数量:" << my_lockerIds.size();
    return true;
}

// 获取指定柜子的尺寸
// @param lockerID 柜子ID
// @return 尺寸字符串，未找到返回 "unknow"
QString LockManager::getSize(int lockerID)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT size FROM lockers WHERE locker_id = ?");
    query.addBindValue(lockerID);
    if (query.exec() && query.next()) {
        return query.value(0).toString();
    }
    return "unknow";
}

// 获取所有柜子ID列表
// @return 柜子ID向量
QVector<int> LockManager::getlockerIds() const
{
    return my_lockerIds;
}

// 获取所有操作日志记录（按时间倒序）
// @return 操作记录列表
QVector<OperationRecord> LockManager::getAllOperations()
{
    QVector<OperationRecord> records;
    QSqlQuery query(m_db);
    query.prepare("SELECT id, timestamp, action, locker_id, details "
                  "FROM operations ORDER BY timestamp DESC");

    if (!query.exec()) {
        qWarning() << "查询操作日志失败:" << query.lastError().text();
        return records;
    }

    while (query.next()) {
        OperationRecord record;
        record.id = query.value(0).toInt();
        record.timestamp = query.value(1).toDateTime();
        record.action = query.value(2).toString();
        record.lockerId = query.value(3).toInt();
        record.details = query.value(4).toString();
        records.append(record);
    }
    return records;
}
bool LockManager::updateUsageStats(const QString &size, double revenueToAdd, int countToAdd) {
    QSqlQuery query(m_db);
    // 获取当前月份 (格式: 2023-10-01)
    QString statMonth = QDate::currentDate().toString("yyyy-MM-01");

    // SQL: 插入或更新。如果该尺寸本月记录已存在，则增加数值；否则新建记录。
    query.prepare("INSERT INTO locker_usage_stats (size, stat_month, usage_count, total_revenue, updated_at) "
                  "VALUES (:size, :month, :count, :revenue, CURRENT_TIMESTAMP) "
                  "ON CONFLICT(size, stat_month) DO UPDATE SET "
                  "usage_count = usage_count + :count, "
                  "total_revenue = total_revenue + :revenue, "
                  "updated_at = CURRENT_TIMESTAMP");

    query.bindValue(":size", size);
    query.bindValue(":month", statMonth);
    query.bindValue(":count", countToAdd);
    query.bindValue(":revenue", revenueToAdd);

    if (!query.exec()) {
        qWarning() << "更新统计数据失败:" << query.lastError().text();
        return false;
    }
    return true;
}

// 计算柜子已存储的小时数
// @param lockerId 柜子ID
// @return 存储小时数，-1表示错误，0表示未使用或时间无效
int LockManager::getLockerlasttime(int lockerId) const
{
    QSqlQuery query(m_db);
    query.prepare("SELECT store_time FROM lockers WHERE locker_id = :locker_id");
    query.bindValue(":locker_id", lockerId);

    if (!query.exec()) {
        qCritical() << "SQL执行失败:" << query.lastError().text();
        return -1;
    }

    if (query.next()) {
        QVariant value = query.value(0);
        if (value.isNull()) return 0;

        QDateTime storeTime = QDateTime::fromString(value.toString(), "yyyy-MM-dd HH:mm:ss");
    storeTime.setTimeZone(QTimeZone::systemTimeZone());
        QDateTime currentTime = QDateTime::currentDateTime();

        qint64 secs = storeTime.secsTo(currentTime);
        if (secs < 0) {
            qWarning() << "存储时间在未来，柜子ID:" << lockerId;
            return 0;
        }

        return static_cast<int>(secs / 3600);
    }

    qWarning() << "未找到柜子ID:" << lockerId;
    return -1;
}

// 获取指定柜子当前状态
// @param lockerId 柜子ID
// @return 状态字符串（如 'free'），未找到返回 "unknow"
QString LockManager::getLockerStatus(int lockerId) const
{
    QSqlQuery query(m_db);
    query.prepare("SELECT status FROM lockers WHERE locker_id = ?");
    query.addBindValue(lockerId);
    if (query.exec() && query.next()) {
        return query.value(0).toString();
    }
    return "unknow";
}

// 更新柜子状态、密码和存储时间
// 成功后记录操作日志
// @param lockerId 柜子ID
// @param status 新状态
// @param password 新密码
// @return 是否更新成功
bool LockManager::updateLockerStatus(int lockerId, const QString &status, const QString &email, const QString &password)
{
    if (!m_db.isOpen()) {
        qWarning() << "数据库未打开";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("UPDATE lockers SET "
                  "status = :status, "
                  "store_time = datetime('now', 'localtime'), "
                  "password = :password, "
                  "email = :email, "
                  "count = count + 1 "
                  "WHERE locker_id = :locker_id");

    query.bindValue(":status", status);
    query.bindValue(":password", password);
    query.bindValue(":email", email);
    query.bindValue(":locker_id", lockerId);

    if (!query.exec()) {
        qCritical() << "更新柜子状态失败:" << query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() <= 0) {
        qWarning() << "未更新任何行，柜子ID可能不存在:" << lockerId;
    }
    if (query.exec()) {
        // 【新增逻辑】如果状态是 'occupied'，说明是存包操作，统计次数+1
        if (status == "occpuied") {
            QString size = getSize(lockerId); // 利用现有函数获取尺寸
            updateUsageStats(size, 0.0, 1);   // 收入+0，次数+1
        }
        return true;
    }
    logOperation(status, lockerId, "deposit");
    return true;
}

// 根据密码查询柜子ID和状态
// @param password 用户输入密码
// @return 匹配的柜子ID，未找到返回 -1
int LockManager::checkMode(const QString &password)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT locker_id, status FROM lockers WHERE password = ?");
    query.addBindValue(password);
    if (query.exec() && query.next()) {
        return query.value(0).toInt();
    }
    return -1;
}

// 释放柜子：重置状态、清空密码和时间
// @param lockerId 要释放的柜子ID
// @return 是否释放成功
bool LockManager::releaseLocker(int lockerId)
{
    if (!m_db.isOpen()) {
        qWarning() << "数据库未打开";
        return false;
    }
    QString size = getSize(lockerId);
    int revenue = getLockermoney(lockerId); // 获取当前柜子产生的费用

    // 2. 写入统计数据表 (locker_usage_stats)
    // 只有当 revenue > 0 时才记录收入，或者根据你的需求即使为0也记录
    if (revenue > 0 || true) { // 这里去掉 "|| true" 可以只记录有收入的操作
        QSqlQuery statsQuery(m_db);
        QString currentMonth = QDate::currentDate().toString("yyyy-MM-01");

        // SQL解释：尝试插入新行，如果该月份该尺寸的记录已存在，则更新收入
        statsQuery.prepare("INSERT INTO locker_usage_stats (size, stat_month, total_revenue, usage_count, updated_at) "
                           "VALUES (:size, :month, :revenue, 0, CURRENT_TIMESTAMP) "
                           "ON CONFLICT(size, stat_month) DO UPDATE SET "
                           "total_revenue = total_revenue + :revenue, "
                           "updated_at = CURRENT_TIMESTAMP");

        statsQuery.bindValue(":size", size);
        statsQuery.bindValue(":month", currentMonth);
        statsQuery.bindValue(":revenue", revenue); // 累加收入

        if (!statsQuery.exec()) {
            qWarning() << "写入统计数据失败:" << statsQuery.lastError().text();
            // 这里可以选择继续执行释放，或者 return false 中断操作
        }
    }
    QSqlQuery query(m_db);
    query.prepare("UPDATE lockers SET "
                  "status = 'free', "
                  "store_time = NULL, "
                  "email = '',"
                  "last_reminder = '',"
                  "password = NULL "
                  "WHERE locker_id = ?");
    query.addBindValue(lockerId);

    if (!query.exec()) {
        qCritical() << "释放柜子失败:" << query.lastError().text();
        return false;
    }

    logOperation("released", lockerId, "Locker released");
    return true;
}

// 记录操作日志（时间、动作、柜子ID、详情）
void LockManager::logOperation(const QString &action, int lockerId, const QString &details)
{
    if (!m_db.isOpen()) return;

    QSqlQuery logQuery(m_db);
    logQuery.prepare("INSERT INTO operations (timestamp, action, locker_id, details) "
                     "VALUES (datetime('now', 'localtime'), ?, ?, ?)");
    logQuery.addBindValue(action);
    logQuery.addBindValue(lockerId);
    logQuery.addBindValue(details);

    if (!logQuery.exec()) {
        qWarning() << "日志记录失败:" << logQuery.lastError().text();
    }
}

LockerUserInfo LockManager::getUserLockerInfo(int lockerId) const {
    LockerUserInfo info;
    info.lockerId = lockerId; // 初始化结构体

    QSqlQuery query(m_db);
    // SQL 语句正确
    query.prepare("SELECT password, email, store_time, last_Reminder FROM lockers WHERE locker_id = :id");
    query.bindValue(":id", lockerId);

    if (query.exec() && query.next()) {
        info.password = query.value(0).toString();        // password
        info.email = query.value(1).toString();           // email
        info.storeTime = query.value(2).toDateTime();     // store_time
        info.lastReminder = query.value(3).toDateTime();  //修复：添加 lastReminder 赋值
    } else {
        qWarning() << "获取用户信息失败:" << query.lastError().text();
        //建议：显式清空或设置默认值，让调用者知道查询失败
        info.password.clear();
        info.email.clear();
        info.storeTime = QDateTime();       // 设置为无效时间
        info.lastReminder = QDateTime();    // 设置为无效时间
        // （可选）您也可以在此处设置一个标志位，如 info.isValid = false;
    }

    return info;
}

bool LockManager::isPasswordInDatabase(const QString &password)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT COUNT(*) FROM lockers WHERE password = ?");
    query.addBindValue(password);

    if (!query.exec()) {
        qWarning() << "查询密码失败:" << query.lastError().text();
        return false;
    }

    if (query.next()) {
        return query.value(0).toInt() > 0; // 如果大于0，表示密码已存在
    }

    return false; // 默认返回false
}

bool LockManager::setlockermoney(QString size,int money){
    QSqlQuery query(m_db);
    query.prepare("UPDATE lockers SET money = :money WHERE size = :size");
    query.bindValue(":money", money);
    query.bindValue(":size", size);

    if (!query.exec()) {
        return false;
    } else {
        return true;
    }
}

QMap<QString, WeeklyUsage> LockManager::getWeeklyUsageData(){

    QMap<QString,WeeklyUsage> weeklyData;

    //获取当前日期和指定周期数的起始日期
    QDate currentDate = QDate::currentDate();

    //计算上周一和上周日
    int currentDayOfWeek = currentDate.dayOfWeek();


    int daysToLastMonday = (currentDayOfWeek == 1) ? 7 : (currentDayOfWeek - 1 + 7);
    QDate startDate = currentDate.addDays(-daysToLastMonday);
    QDate endDate = startDate.addDays(6);

    QSqlQuery query(m_db);
    query.prepare(
        "SELECT strftime('%w', store_time) as day_of_week, "
        "size, COUNT(*) as usage_count "
        "FROM lockers "
        "WHERE store_time BETWEEN :start_date AND :end_date "
        "AND status = 'occpuied' "
        "Group BY day_of_week, size"
        );

    query.bindValue(":start_date", startDate.toString("yyyy-MM-dd"));
    query.bindValue(":end_date", endDate.toString("yyyy-MM-dd"));

    if(!query.exec()){
        qWarning()<<"查询每周使用数据失败:"<< query.lastError().text();
        return weeklyData;
    }

    //周日到周六
    QStringList days = {"1","2","3","4","5","6","7"};

    for(const QString &day : days)
    {
        WeeklyUsage usage{0,0,0,0};
        weeklyData[day] = usage;
    }

    while(query.next()){
        QString day = query.value(0).toString();
        QString size = query.value(1).toString();

        int count = query.value(2).toInt();

        if(weeklyData.contains(day)){
            WeeklyUsage &usage = weeklyData[day];

            if(size == "small") usage.small = count;
            else if(size == "medium") usage.medium = count;
            else if(size == "big") usage.big = count;
            else if(size == "huge") usage.huge = count;
        }
    }
    return weeklyData;
}

QMap<QString,DailyRevenue> LockManager::getWeeklyRevenueData(){


    QMap<QString,DailyRevenue> revenueDate;

    //获取当前日期和指定周期数的起始日期
    QDate currentDate = QDate::currentDate();

    //计算上周一和上周日
    int currentDayOfWeek = currentDate.dayOfWeek();

    int daysToLastMonday = (currentDayOfWeek == 1) ? 7 : (currentDayOfWeek - 1 + 7);
    QDate startDate = currentDate.addDays(-daysToLastMonday);
    QDate endDate = startDate.addDays(6);

    QSqlQuery query(m_db);
    query.prepare(
        "SELECT strftime('%w', store_time) as day_of_week,"
        "size, COUNT(*) as usage_count "
        "FROM lockers "
        "WHERE store_time BETWEEN :start_date AND :end_date "
        "AND status = 'occpuied' "
        "Group BY day_of_week, size"
        );
    query.bindValue(":start_date", startDate.toString("yyyy-MM-dd"));
    query.bindValue(":end_date",endDate.toString("yyyy-MM-dd"));

    if(!query.exec()){
        qWarning()<<"查询每周收益失败:"<< query.lastError().text();
        return revenueDate;
    }

    QStringList days = {"1","2","3","4","5","6","7"};

    for(const QString &day : days)
    {
        DailyRevenue DailyRevenue{0,0,0,0,0};
        revenueDate[day] = DailyRevenue;
    }

    //填充数据
    while(query.next()){
        QString day = query.value(0).toString();
        QString size = query.value(1).toString();

        int count = query.value(2).toInt();

        if(revenueDate.contains(day)){
            DailyRevenue &revenue = revenueDate[day];
            if(size == "small") {
                revenue.smallRevenue = count * getmoney("small");

            }
            else if(size == "medium") {
                revenue.mediumRevenue = count * getmoney("medium");

            }
            else if(size == "big") {
                revenue.bigRevenue = count * getmoney("big");

            }
            else if(size == "huge") {
                revenue.hugeRevenue = count * getmoney("huge");

            }

            revenue.totalRevenue = revenue.smallRevenue + revenue.mediumRevenue + revenue.bigRevenue + revenue.hugeRevenue;

        }

    }
    return revenueDate;

}

//根据lockerId获取柜子的价钱
int LockManager::getLockermoney(int lockerId){
    QSqlQuery query(m_db);
    query.prepare("SELECT money FROM lockers WHERE locker_id = ?");
    query.addBindValue(lockerId);
    if(query.exec()  && query.next()){
        return query.value(0).toInt();
    }
    return 0;
}

//根据尺寸获取柜子价钱
int LockManager::getmoney(QString size){
    QSqlQuery query(m_db);
    query.prepare("SELECT money FROM lockers WHERE size = ?");
    query.addBindValue(size);
    if(query.exec() && query.next()){
        return query.value(0).toInt();
    }
    return 0;
}
// ... 前面的代码保持不变，直到最后两个函数 ...

// 修正拼写错误 + 使用正确的类型（全局的 SizeUsage / SizeRevenue / ReportPeriod）
SizeUsage LockManager::getUsageStats(ReportPeriod period)
{
    SizeUsage s{};

    QSqlQuery query(m_db);

    if (period == LastWeek)
    {
        auto data = getWeeklyUsageData();   // 修正拼写：Weely → Weekly
        for (const auto& u : data)
        {
            s.small  += u.small;
            s.medium += u.medium;
            s.big    += u.big;
            s.huge   += u.huge;
        }
        return s;
    }

    QString sql;
    QString param;

    if (period == LastMonth)
    {
        QDate last = QDate::currentDate().addMonths(-1);
        param = last.toString("yyyy-MM-01");
        sql = "SELECT size, usage_count FROM locker_usage_stats WHERE stat_month = ?";
    }
    else  // LastYear
    {
        QDate start = QDate::currentDate().addYears(-1);
        param = start.toString("yyyy-MM-01");
        sql = "SELECT size, SUM(usage_count) AS usage_count "
              "FROM locker_usage_stats WHERE stat_month >= ? GROUP BY size";
    }

    query.prepare(sql);
    query.bindValue(0, param);

    if (query.exec())
    {
        while (query.next())
        {
            QString sizeStr = query.value(0).toString().toLower();
            int cnt = query.value(1).toInt();

            if (sizeStr == "small")   s.small  = cnt;
            else if (sizeStr == "medium") s.medium = cnt;
            else if (sizeStr == "big")    s.big    = cnt;
            else if (sizeStr == "huge")   s.huge   = cnt;
        }
    }
    else
    {
        qWarning() << "getUsageStats 查询失败:" << query.lastError().text();
    }

    return s;
}

SizeRevenue LockManager::getRevenueStats(ReportPeriod period)
{
    SizeRevenue r{};

    QSqlQuery query(m_db);

    if (period == LastWeek)
    {
        auto data = getWeeklyRevenueData();
        for (const auto& rev : data)
        {
            r.small  += rev.smallRevenue;
            r.medium += rev.mediumRevenue;
            r.big    += rev.bigRevenue;
            r.huge   += rev.hugeRevenue;
        }
        return r;
    }

    QString sql;
    QString param;

    if (period == LastMonth)
    {
        QDate last = QDate::currentDate().addMonths(-1);
        param = last.toString("yyyy-MM-01");
        sql = "SELECT size, total_revenue FROM locker_usage_stats WHERE stat_month = ?";
    }
    else
    {
        QDate start = QDate::currentDate().addYears(-1);
        param = start.toString("yyyy-MM-01");
        sql = "SELECT size, SUM(total_revenue) AS total_revenue "
              "FROM locker_usage_stats WHERE stat_month >= ? GROUP BY size";
    }

    query.prepare(sql);
    query.bindValue(0, param);

    if (query.exec())
    {
        while (query.next())
        {
            QString sizeStr = query.value(0).toString().toLower();
            double val = query.value(1).toDouble();

            if (sizeStr == "small")   r.small  = val;
            else if (sizeStr == "medium") r.medium = val;
            else if (sizeStr == "big")    r.big    = val;
            else if (sizeStr == "huge")   r.huge   = val;
        }
    }
    else
    {
        qWarning() << "getRevenueStats 查询失败:" << query.lastError().text();
    }

    return r;
}
