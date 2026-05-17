QT       += core gui sql network multimedia multimediawidgets charts serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    QXlsx/source/xlsxabstractooxmlfile.cpp \
    QXlsx/source/xlsxabstractsheet.cpp \
    QXlsx/source/xlsxcell.cpp \
    QXlsx/source/xlsxcellformula.cpp \
    QXlsx/source/xlsxcelllocation.cpp \
    QXlsx/source/xlsxcellrange.cpp \
    QXlsx/source/xlsxcellreference.cpp \
    QXlsx/source/xlsxchart.cpp \
    QXlsx/source/xlsxchartsheet.cpp \
    QXlsx/source/xlsxcolor.cpp \
    QXlsx/source/xlsxconditionalformatting.cpp \
    QXlsx/source/xlsxcontenttypes.cpp \
    QXlsx/source/xlsxdatavalidation.cpp \
    QXlsx/source/xlsxdatetype.cpp \
    QXlsx/source/xlsxdocpropsapp.cpp \
    QXlsx/source/xlsxdocpropscore.cpp \
    QXlsx/source/xlsxdocument.cpp \
    QXlsx/source/xlsxdrawing.cpp \
    QXlsx/source/xlsxdrawinganchor.cpp \
    QXlsx/source/xlsxformat.cpp \
    QXlsx/source/xlsxmediafile.cpp \
    QXlsx/source/xlsxnumformatparser.cpp \
    QXlsx/source/xlsxrelationships.cpp \
    QXlsx/source/xlsxrichstring.cpp \
    QXlsx/source/xlsxsharedstrings.cpp \
    QXlsx/source/xlsxsimpleooxmlfile.cpp \
    QXlsx/source/xlsxstyles.cpp \
    QXlsx/source/xlsxtheme.cpp \
    QXlsx/source/xlsxutility.cpp \
    QXlsx/source/xlsxworkbook.cpp \
    QXlsx/source/xlsxworksheet.cpp \
    QXlsx/source/xlsxzipreader.cpp \
    QXlsx/source/xlsxzipwriter.cpp \
    admin.cpp \
    adminlocker.cpp \
    adminmenu.cpp \
    agreementdialog.cpp \
    defaultvideo.cpp \
    depositview.cpp \
    emailconfigdialog.cpp \
    extrapay.cpp \
    helpPage.cpp \
    languagemanager.cpp \
    lockmanager.cpp \
    main.cpp \
    mainwindow.cpp \
    msgbox.cpp \
    passwordinput.cpp \
    payview.cpp \
    pricesetting.cpp \
    report.cpp \
    retrieveview.cpp \
    scrollimagewidget.cpp \
    statements.cpp \
    vedioplayer.cpp

HEADERS += \
    QXlsx/header/xlsxabstractooxmlfile.h \
    QXlsx/header/xlsxabstractooxmlfile_p.h \
    QXlsx/header/xlsxabstractsheet.h \
    QXlsx/header/xlsxabstractsheet_p.h \
    QXlsx/header/xlsxcell.h \
    QXlsx/header/xlsxcell_p.h \
    QXlsx/header/xlsxcellformula.h \
    QXlsx/header/xlsxcellformula_p.h \
    QXlsx/header/xlsxcelllocation.h \
    QXlsx/header/xlsxcellrange.h \
    QXlsx/header/xlsxcellreference.h \
    QXlsx/header/xlsxchart.h \
    QXlsx/header/xlsxchart_p.h \
    QXlsx/header/xlsxchartsheet.h \
    QXlsx/header/xlsxchartsheet_p.h \
    QXlsx/header/xlsxcolor_p.h \
    QXlsx/header/xlsxconditionalformatting.h \
    QXlsx/header/xlsxconditionalformatting_p.h \
    QXlsx/header/xlsxcontenttypes_p.h \
    QXlsx/header/xlsxdatavalidation.h \
    QXlsx/header/xlsxdatavalidation_p.h \
    QXlsx/header/xlsxdatetype.h \
    QXlsx/header/xlsxdocpropsapp_p.h \
    QXlsx/header/xlsxdocpropscore_p.h \
    QXlsx/header/xlsxdocument.h \
    QXlsx/header/xlsxdocument_p.h \
    QXlsx/header/xlsxdrawing_p.h \
    QXlsx/header/xlsxdrawinganchor_p.h \
    QXlsx/header/xlsxformat.h \
    QXlsx/header/xlsxformat_p.h \
    QXlsx/header/xlsxglobal.h \
    QXlsx/header/xlsxmediafile_p.h \
    QXlsx/header/xlsxnumformatparser_p.h \
    QXlsx/header/xlsxrelationships_p.h \
    QXlsx/header/xlsxrichstring.h \
    QXlsx/header/xlsxrichstring_p.h \
    QXlsx/header/xlsxsharedstrings_p.h \
    QXlsx/header/xlsxsimpleooxmlfile_p.h \
    QXlsx/header/xlsxstyles_p.h \
    QXlsx/header/xlsxtheme_p.h \
    QXlsx/header/xlsxutility_p.h \
    QXlsx/header/xlsxworkbook.h \
    QXlsx/header/xlsxworkbook_p.h \
    QXlsx/header/xlsxworksheet.h \
    QXlsx/header/xlsxworksheet_p.h \
    QXlsx/header/xlsxzipreader_p.h \
    QXlsx/header/xlsxzipwriter_p.h \
    admin.h \
    adminlocker.h \
    adminmenu.h \
    agreementdialog.h \
    common_types.h \
    defaultvideo.h \
    depositview.h \
    emailconfigdialog.h \
    extrapay.h \
    helpPage.h \
    languagemanager.h \
    lockmanager.h \
    mainwindow.h \
    msgbox.h \
    passwordinput.h \
    payview.h \
    pricesetting.h \
    report.h \
    retrieveview.h \
    scrollimagewidget.h \
    statements.h \
    vedioplayer.h

FORMS += \
    admin.ui \
    adminlocker.ui \
    adminmenu.ui \
    defaultvideo.ui \
    depositview.ui \
    extrapay.ui \
    helpPage.ui \
    mainwindow.ui \
    msgbox.ui \
    passwordinput.ui \
    payview.ui \
    pricesetting.ui \
    report.ui \
    retrieveview.ui \
    statements.ui \
    vedioplayer.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    res.qrc

DISTFILES += \
    QXlsx/CMakeLists.txt \
    QXlsx/QXlsx.pri \
    QXlsx/cmake/modules/CPackConfig.cmake \
    QXlsx/cmake/modules/qxlsx-config-version.cmake.in \
    QXlsx/cmake/modules/qxlsx-config.cmake.in

SUBDIRS += \
    QXlsx/QXlsx.pro


