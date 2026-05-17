#ifndef LOCKMANAGER_H
#define LOCKMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDir>
#include <QVector>
#include <QTimer>
#include <QSslSocket>
#include <QMap>
#include <QDateTime>
#include "common_types.h"

// ── 全部结构体和枚举移到全局命名空间 ──
struct WeeklyUsage {
    int small = 0;
    int medium = 0;
    int big = 0;
    int huge = 0;
};

struct DailyRevenue {
    int smallRevenue = 0;
    int mediumRevenue = 0;
    int bigRevenue = 0;
    int hugeRevenue = 0;
    int totalRevenue = 0;
};

struct OperationRecord {
    int id;
    QDateTime timestamp;
    QString action;
    int lockerId;
    QString details;
};

struct LockerUserInfo {
    int lockerId;
    QString email;
    QString password;
    QDateTime storeTime;
    QDateTime lastReminder;
};



class LockManager : public QObject
{
    Q_OBJECT

public:
    static LockManager& instance() {
        static LockManager instance;
        return instance;
    }

    struct EmailConfig {
        QString smtpServer = "smtp.qq.com";
        int smtpPort = 465;
        QString username = "2055269032@qq.com";
        QString password = "grbsppmnrliwcidf";
        QString senderAddress;
        QString senderName = "储物柜系统";
        bool useSSL = true;

        bool isValid() const {
            return !smtpServer.isEmpty() && !username.isEmpty() && !password.isEmpty();
        }
    };

    // ── 这里不再重复定义结构体和枚举 ──

    void setEmailConfig(const EmailConfig &config);
    EmailConfig emailConfig() const;

    bool sendReminderEmail(int lockerId, const QString &recipient);
    bool sendTestEmail(const QString &recipient);

    LockManager(const LockManager&) = delete;
    LockManager& operator=(const LockManager&) = delete;

    bool initcheckroom(int lockercount);
    QVector<int> getlockerIds() const;
    QString getLockerStatus(int lockerId) const;
    int checkMode(const QString &password);
    bool updateLockerStatus(int lockerId, const QString &status, const QString &email, const QString &password = "");
    bool releaseLocker(int lockerId);
    void logOperation(const QString &action, int lockerId, const QString &details);
    QString getSize(int lockerID);
    int getLockerlasttime(int lockerId) const;
    bool deleteOperation(int recordId);
    QVector<OperationRecord> getAllOperations();
    void checkExpiringLockers();
    LockerUserInfo getUserLockerInfo(int lockerId) const;
    bool isPasswordInDatabase(const QString &password);
    bool setlockermoney(QString size, int money);
    QMap<QString, WeeklyUsage> getWeeklyUsageData();          // 注意：改成正确拼写
    QMap<QString, DailyRevenue> getWeeklyRevenueData();
    int getLockermoney(int lockerId);
    int getmoney(QString size);
    bool updateUsageStats(const QString &size, double revenueToAdd, int countToAdd);

    SizeUsage getUsageStats(ReportPeriod period);
    SizeRevenue getRevenueStats(ReportPeriod period);

private:
    explicit LockManager(QObject *parent = nullptr);
    ~LockManager();

    bool waitForResponse(QSslSocket *socket, const QString &expectedResponse, int timeout = 3000);
    void sendCommand(QSslSocket *socket, const QString &command);

    QSqlDatabase m_db;
    QVector<int> my_lockerIds;
    EmailConfig m_emailConfig;
    QTimer *m_checkTimer;
};

#endif // LOCKMANAGER_H
