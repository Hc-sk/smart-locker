#include "languageManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

// 获取单例实例
LanguageManager& LanguageManager::instance()
{
    static LanguageManager instance;
    return instance;
}

// 加载语言文件（JSON 格式）
// 解析多语言键值对，存储到 m_languages
// 返回是否加载成功
bool LanguageManager::loadLanguages(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("无法打开语言文件: %s", qUtf8Printable(filePath));
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull()) {
        qWarning("JSON解析失败: %s", qUtf8Printable(filePath));
        return false;
    }

    QJsonObject root = doc.object();
    m_languages.clear();

    // 遍历 JSON 中的每种语言
    for (auto it = root.begin(); it != root.end(); ++it) {
        QString langCode = it.key();

        if (it.value().isObject()) {
            QJsonObject langObj = it.value().toObject();
            QMap<QString, QString> translations;

            // 遍历该语言下的所有翻译项
            for (auto key = langObj.begin(); key != langObj.end(); ++key) {
                if (key.value().isString()) {
                    translations[key.key()] = key.value().toString();
                }
            }
            m_languages[langCode] = translations;
        }
    }

    // 若当前语言不存在，则切换到第一个可用语言
    if (!m_languages.contains(m_currentLanguage)) {
        if (!m_languages.isEmpty()) {
            m_currentLanguage = m_languages.firstKey();
            qWarning() << "默认语言" << "en_US" << "未找到，已使用" << m_currentLanguage;
        } else {
            qWarning() << "未加载任何语言";
        }
    }

    return !m_languages.isEmpty();
}

// 设置当前语言
// 若语言有效且不同，则更新并发出 languageChanged 信号
void LanguageManager::setLanguage(const QString& langCode)
{
    if (m_languages.contains(langCode)) {
        if (langCode != m_currentLanguage) {
            m_currentLanguage = langCode;
            emit languageChanged(); // 通知界面刷新语言
        }
    } else {
        qWarning() << "尝试设置无效语言:" << langCode
                   << "，可用语言:" << availableLanguages();
    }
}

// 根据键名查找当前语言下的翻译文本
// 若未找到语言或翻译项，则返回原 key（便于调试）
QString LanguageManager::tra(const QString& key) const
{
    auto langIt = m_languages.constFind(m_currentLanguage);
    if (langIt == m_languages.constEnd()) {
        qWarning() << "未找到语言配置:" << m_currentLanguage;
        qDebug()<<key;
        return key;
    }

    const auto& langMap = langIt.value();
    auto keyIt = langMap.constFind(key);
    if (keyIt == langMap.constEnd()) {
        qWarning() << "[" << m_currentLanguage << "] 缺少翻译键:" << key;
        return key;
    }

    return keyIt.value();
}

// 获取所有已加载的语言代码列表（如 en_US, zh_CN）
QStringList LanguageManager::availableLanguages() const
{
    return m_languages.keys();
}
