#include "mainwindow.h"
#include <QApplication>


int main(int argc, char *argv[])
{

    QApplication a(argc, argv);

    LanguageManager::instance().loadLanguages(":/i18n.json");  // 加载语言文件

    LanguageManager::instance().setLanguage("zh_CN");      // 设置默认语言

    MainWindow w;
    w.show();

    return a.exec();
}
