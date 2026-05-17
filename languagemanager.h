#ifndef LANGUAGE_MANAGER_H
#define LANGUAGE_MANAGER_H

#include <QObject>
#include <QMap>
#include <QString>
#include <QStringList>

class LanguageManager : public QObject
{
    Q_OBJECT
public:
    // 获取单例实例
    static LanguageManager& instance();

    // 加载语言文件
    bool loadLanguages(const QString& filePath);

    // 设置当前语言
    void setLanguage(const QString& langCode);

    // 获取翻译文本
    QString tra(const QString& key) const;

    // 获取可用语言列表
    QStringList availableLanguages() const;

    // 获取当前语言
    QString currentLanguage() const { return m_currentLanguage; }

signals:

    //语言改变信号
    void languageChanged();

private:

    // 私有构造函数
    LanguageManager() = default;

    // 默认语言
    QString m_currentLanguage = "zh_CN";

    // 语言数据映射
    QMap<QString, QMap<QString, QString>> m_languages;
};

#endif // LANGUAGE_MANAGER_H
