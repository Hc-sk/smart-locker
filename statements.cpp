#include "statements.h"
#include "ui_statements.h"
#include <languagemanager.h>
#include <lockmanager.h>
#include <QtCharts>
#include <adminmenu.h>
#include <QStringView>
#include <msgbox.h>
#include <QTabWidget>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QEventLoop>
#include <QProgressDialog>
#include <QMessageBox>
#include "./QXlsx/header/xlsxdocument.h"
#include "./QXlsx/header/xlsxformat.h"

using SizeUsage = ::SizeUsage;
using SizeRevenue = ::SizeRevenue;

statements::statements(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::statements)
    , currentPage(0)
{
    ui->setupUi(this);
    QString tabStyle = R"(
        QTabWidget::pane {
            border: 1px solid #DDE5ED;
            background: #FFFFFF;
            border-radius: 6px;
        }
        QTabBar::tab {
            background-color: #F0F4F8;
            color: #333333;
            font-size: 13px;
            font-weight: bold;
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
            border: 1px solid #DDE5ED;
            border-bottom: none;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            padding: 8px 18px;
            min-width: 80px;
            margin-right: 2px;
        }
        QTabBar::tab:selected {
            background-color: #FFFFFF;
            border-bottom: 2px solid #4A90E2;
            color: #2C3E50;
        }
        QTabBar::tab:hover:!selected {
            background-color: #E1EEF7;
            color: #333333;
        }
        QTabBar::tab:pressed {
            background-color: #C7DBEC;
        }
    )";
    qApp->setStyleSheet(qApp->styleSheet() + tabStyle);
    ui->stackwidget->setCurrentIndex(currentPage);
    setWindowFlags(Qt::FramelessWindowHint);
    updateUI();
    createUsageTabs();
    createRevenueTabs();
    setbackground(":/pic/background.png");
}

statements::~statements()
{
    delete ui;
}

void statements::on_userreportBtn_clicked()
{
    currentPage = 0;
    ui->stackwidget->setCurrentIndex(currentPage);
}

void statements::on_moneyreportBtn_clicked()
{
    currentPage = 1;
    ui->stackwidget->setCurrentIndex(currentPage);
}

void statements::on_OperationreportBtn_clicked()  // 注意：这里改成小写 o，与 UI 对象名匹配
{
    currentPage = 2;
    ui->stackwidget->setCurrentIndex(currentPage);
}

void statements::updateUI()
{
    ui->userreportBtn->setText(LanguageManager::instance().tra("userreport"));
    ui->moneyreportBtn->setText(LanguageManager::instance().tra("moneyreport"));
    ui->returnBtn->setText(LanguageManager::instance().tra("return"));

}

void statements::createUsageTabs()
{
    QTabWidget* tabs = new QTabWidget(this);
    QStringList names = {
        LanguageManager::instance().tra("lastweek"),
        LanguageManager::instance().tra("lastmonth"),
        LanguageManager::instance().tra("lastyear")
    };
    ReportPeriod periods[3] = {LastWeek, LastMonth, LastYear};

    for (int i = 0; i < 3; ++i) {
        QWidget* page = new QWidget();
        QVBoxLayout* v = new QVBoxLayout(page);
        createPeriodChart(v, periods[i], true);
        tabs->addTab(page, names[i]);
    }

    QLayout* old = ui->usetest->layout();
    if (!old) {
        old = new QVBoxLayout(ui->usetest);
        ui->usetest->setLayout(old);
    } else {
        QLayoutItem* item;
        while ((item = old->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
    }
    old->addWidget(tabs);
}

void statements::createRevenueTabs()
{
    QTabWidget* tabs = new QTabWidget(this);
    QStringList names = {
        LanguageManager::instance().tra("lastweek"),
        LanguageManager::instance().tra("lastmonth"),
        LanguageManager::instance().tra("lastyear")
    };
    ReportPeriod periods[3] = {LastWeek, LastMonth, LastYear};

    for (int i = 0; i < 3; ++i) {
        QWidget* page = new QWidget();
        QVBoxLayout* v = new QVBoxLayout(page);
        createPeriodChart(v, periods[i], false);
        tabs->addTab(page, names[i]);
    }

    QLayout* old = ui->moneytest->layout();
    if (!old) {
        old = new QVBoxLayout(ui->moneytest);
        ui->moneytest->setLayout(old);
    } else {
        QLayoutItem* item;
        while ((item = old->takeAt(0)) != nullptr) {
            delete item->widget();
            delete item;
        }
    }
    old->addWidget(tabs);
}

void statements::createPeriodChart(QVBoxLayout* layout, ReportPeriod period, bool isUsage)
{
    LockManager &m = LockManager::instance();
    SizeUsage usage = m.getUsageStats(period);
    SizeRevenue revenue = m.getRevenueStats(period);
    int totalCount = usage.small + usage.medium + usage.big + usage.huge;
    double totalRev = revenue.small + revenue.medium + revenue.big + revenue.huge;

    QString periodText;
    if (period == LastWeek) {
        periodText = LanguageManager::instance().tra("lastweek");
    } else if (period == LastMonth) {
        periodText = LanguageManager::instance().tra("lastmonth");
    } else {
        periodText = LanguageManager::instance().tra("lastyear");
    }

    // ==================== 1. 时间序列柱状图 ====================
    QChart* timeChart = new QChart();

    // 设置全局字体（影响柱子标签、轴标签等）
    QFont globalFont("Microsoft YaHei", 11, QFont::Bold);
    timeChart->setFont(globalFont);

    // 标题字体可以单独再大一点（可选）
    QFont titleFont("Microsoft YaHei", 13, QFont::Bold);
    timeChart->setTitleFont(titleFont);

    QBarSeries* series = new QBarSeries();
    series->setLabelsVisible(true);
    series->setLabelsPosition(QAbstractBarSeries::LabelsInsideEnd);  // 内部上方
    series->setBarWidth(0.7);  // 柱子宽度稍宽

    // if (period == LastWeek) {
    //     QMap<QString, WeeklyUsage> weekData = m.getWeeklyUsageData();
    //     QMap<QString, DailyRevenue> revData = m.getWeeklyRevenueData();
    //     QStringList days = {"1","2","3","4","5","6","7"};

    //     if (isUsage) {
    //         QBarSet *s0 = new QBarSet(LanguageManager::instance().tra("small"));
    //         QBarSet *s1 = new QBarSet(LanguageManager::instance().tra("medium"));
    //         QBarSet *s2 = new QBarSet(LanguageManager::instance().tra("big"));
    //         QBarSet *s3 = new QBarSet(LanguageManager::instance().tra("huge"));

    //         for (const QString& d : days) {
    //             auto u = weekData.value(d, WeeklyUsage{0,0,0,0});
    //             *s0 << u.small;
    //             *s1 << u.medium;
    //             *s2 << u.big;
    //             *s3 << u.huge;
    //         }
    //         series->append(s0);
    //         series->append(s1);
    //         series->append(s2);
    //         series->append(s3);

    //         timeChart->setTitle(periodText + " " + LanguageManager::instance().tra("usage_chart_title_suffix"));
    //     } else {
    //         QBarSet *s0 = new QBarSet(LanguageManager::instance().tra("smallRevenue"));
    //         QBarSet *s1 = new QBarSet(LanguageManager::instance().tra("mediumRevenue"));
    //         QBarSet *s2 = new QBarSet(LanguageManager::instance().tra("bigRevenue"));
    //         QBarSet *s3 = new QBarSet(LanguageManager::instance().tra("hugeRevenue"));
    //         QBarSet *s4 = new QBarSet(LanguageManager::instance().tra("totalRevenue"));

    //         for (const QString& d : days) {
    //             auto r = revData.value(d, DailyRevenue{0,0,0,0,0});
    //             *s0 << r.smallRevenue;
    //             *s1 << r.mediumRevenue;
    //             *s2 << r.bigRevenue;
    //             *s3 << r.hugeRevenue;
    //             *s4 << r.totalRevenue;
    //         }
    //         series->append(s0);
    //         series->append(s1);
    //         series->append(s2);
    //         series->append(s3);
    //         series->append(s4);

    //         timeChart->setTitle(periodText + " " + LanguageManager::instance().tra("revenue_chart_title_suffix"));
    //     }

    // } else {
        // 全年/全月数据：每种柜子只有1个总计值
        QBarSet* s0 = new QBarSet(LanguageManager::instance().tra("small"));
        QBarSet* s1 = new QBarSet(LanguageManager::instance().tra("medium"));
        QBarSet* s2 = new QBarSet(LanguageManager::instance().tra("big"));
        QBarSet* s3 = new QBarSet(LanguageManager::instance().tra("huge"));

        if (isUsage) {
            *s0 << usage.small;
            *s1 << usage.medium;
            *s2 << usage.big;
            *s3 << usage.huge;
        } else {
            *s0 << revenue.small;
            *s1 << revenue.medium;
            *s2 << revenue.big;
            *s3 << revenue.huge;
        }

        series->append(s0);
        series->append(s1);
        series->append(s2);
        series->append(s3);

        timeChart->addSeries(series);

        // 【关键修改 1】：X轴只放一个分类标签，防止柱子被错误地挤到左边
        QStringList cats = { periodText + "总计" };
        QBarCategoryAxis* x = new QBarCategoryAxis();
        x->append(cats);

        QFont axisFont("Microsoft YaHei", 11, QFont::Bold);
        x->setLabelsFont(axisFont);
        x->setLabelsAngle(0);  // 只有1个标签，不需要旋转，水平显示最清晰

        timeChart->addAxis(x, Qt::AlignBottom);
        series->attachAxis(x);

        timeChart->setTitle(periodText + " " + LanguageManager::instance().tra(isUsage ? "usage_chart_title_suffix" : "revenue_chart_title_suffix"));
    // }

    if (series->count() == 0) {
        QBarSet *empty = new QBarSet(LanguageManager::instance().tra("no_data"));
        *empty << 0 << 0 << 0 << 0;
        series->append(empty);
    }



    // 【关键修改 2】：优化柱状图图例位置和边距，防止图例显示成 "小..."
    timeChart->legend()->setVisible(true);
    timeChart->legend()->setAlignment(Qt::AlignBottom); // 移到下方，横向空间更大，不会截断
    timeChart->legend()->setFont(QFont("Microsoft YaHei", 10));
    timeChart->setMargins(QMargins(10, 10, 10, 10));    // 减小图表白边

    QChartView* timeView = new QChartView(timeChart);
    timeView->setRenderHint(QPainter::Antialiasing);

    // ==================== 2. 饼图（占比） ====================
    QPieSeries* pieSeries = new QPieSeries();

    // 饼图大小适中
    pieSeries->setPieSize(0.55);

    QStringList sizeLabels = {
        LanguageManager::instance().tra("smalls"),
        LanguageManager::instance().tra("mediums"),
        LanguageManager::instance().tra("bigs"),
        LanguageManager::instance().tra("huges")
    };
    qreal values[4] = {static_cast<qreal>(usage.small),
                       static_cast<qreal>(usage.medium),
                       static_cast<qreal>(usage.big),
                       static_cast<qreal>(usage.huge)};
    qreal revValues[4] = {revenue.small, revenue.medium, revenue.big, revenue.huge};

    // 字体不加粗，9或10号字，看起来更精致
    QFont labelFont("Microsoft YaHei", 10, QFont::Normal);

    if (isUsage) {
        if (totalCount > 0) {
            for (int i = 0; i < 4; ++i) {
                if (values[i] > 0) {
                    QPieSlice *slice = new QPieSlice(sizeLabels[i], values[i]);
                    pieSeries->append(slice);

                    // 【核心修复1】：绝对不要在循环中用 slice->percentage()！
                    // 用我们自己一开始就算好的全局总数 totalCount 来精确计算百分比
                    double p = (values[i] / totalCount) * 100.0;

                    // 【核心修复2】：引线外只显示数字百分比，极短，彻底告别被截断！
                    slice->setLabel(QString("%1%").arg(p, 0, 'f', 1));
                    slice->setLabelVisible(true);
                    slice->setLabelFont(labelFont);
                    slice->setLabelPosition(QPieSlice::LabelOutside);

                    slice->setExploded(true);
                    slice->setExplodeDistanceFactor(0.04);
                    slice->setLabelArmLengthFactor(0.04);
                }
            }
        }
    } else {
        if (totalRev > 0) {
            for (int i = 0; i < 4; ++i) {
                if (revValues[i] > 0) {
                    QPieSlice *slice = new QPieSlice(sizeLabels[i], revValues[i]);
                    pieSeries->append(slice);

                    // 同理，用全局总收入 totalRev 算绝对正确的百分比
                    double p = (revValues[i] / totalRev) * 100.0;

                    // 同样只显示数字百分比
                    slice->setLabel(QString("%1%").arg(p, 0, 'f', 1));
                    slice->setLabelVisible(true);
                    slice->setLabelFont(labelFont);
                    slice->setLabelPosition(QPieSlice::LabelOutside);

                    slice->setExploded(true);
                    slice->setExplodeDistanceFactor(0.04);
                    slice->setLabelArmLengthFactor(0.04);
                }
            }
        }
    }

    QChart* pieChart = new QChart();
    pieChart->addSeries(pieSeries);
    pieChart->setTitle(periodText + " " + LanguageManager::instance().tra(isUsage ? "usage_pie_title" : "revenue_pie_title"));

    QList<QLegendMarker*> markers = pieChart->legend()->markers(pieSeries);
    int markerIndex = 0;

    for (int i = 0; i < 4; ++i) {
        bool hasData = isUsage ? (values[i] > 0) : (revValues[i] > 0);
        if (hasData && markerIndex < markers.size()) {
            markers.at(markerIndex)->setLabel(sizeLabels[i]);
            markerIndex++;
        }
    }

    // 1. 设置图例样式
    pieChart->legend()->setVisible(true);
    // 【修改一】：把图例重新放回底部！因为现在文字短了，放底部完全放得下，且能释放大量的横向空间！
    pieChart->legend()->setAlignment(Qt::AlignBottom);
    pieChart->legend()->setFont(QFont("Microsoft YaHei", 9)); // 字体用9号，避免太挤

    // 【修改二】：增加一点点左右边距。不要全设为0，左右留出10像素，防止 "25.0%" 撞墙
    pieChart->setMargins(QMargins(10, 0, 10, 0));

    QChartView* pieView = new QChartView(pieChart);
    pieView->setRenderHint(QPainter::Antialiasing);
    pieView->setMinimumSize(250, 250);
    pieView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // ==================== 3. 专业表格 ====================
    // （这部分代码保持你原来的不变，不用改）
    QTableWidget* table = new QTableWidget(4, 3);
    table->setHorizontalHeaderLabels({
        LanguageManager::instance().tra("size"),
        isUsage ? LanguageManager::instance().tra("usage_count_column") : LanguageManager::instance().tra("revenue_column"),
        LanguageManager::instance().tra("percentage_column")
    });
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);

    QString sizeNames[4] = {
        LanguageManager::instance().tra("small"),
        LanguageManager::instance().tra("medium"),
        LanguageManager::instance().tra("big"),
        LanguageManager::instance().tra("huge")
    };

    int counts[4] = {usage.small, usage.medium, usage.big, usage.huge};
    double revs[4] = {revenue.small, revenue.medium, revenue.big, revenue.huge};
    double total = isUsage ? totalCount : totalRev;

    for (int i = 0; i < 4; ++i) {
        table->setItem(i, 0, new QTableWidgetItem(sizeNames[i]));
        if (isUsage) {
            table->setItem(i, 1, new QTableWidgetItem(QString::number(counts[i])));
            double p = total > 0 ? counts[i] * 100.0 / total : 0.0;
            table->setItem(i, 2, new QTableWidgetItem(QString::number(p, 'f', 1) + "%"));
        } else {
            table->setItem(i, 1, new QTableWidgetItem(QString::number(revs[i], 'f', 2)));
            double p = total > 0 ? revs[i] * 100.0 / total : 0.0;
            table->setItem(i, 2, new QTableWidgetItem(QString::number(p, 'f', 1) + "%"));
        }
    }

    // ==================== 布局 ====================
    QHBoxLayout* top = new QHBoxLayout();
    // 【关键修改 5】：把原来的 2:1 改为 3:2，给右侧饼图区域多稍微分一点点横向空间，彻底杜绝截断
    top->addWidget(timeView, 3);
    top->addWidget(pieView, 2);

    layout->addLayout(top);
    layout->addWidget(table);


    // ==================== 4. 导出报表按钮 ====================
    QPushButton* exportBtn = new QPushButton();

    // 动态生成按钮文本：例如 "导出上周使用情况报表" 或 "导出全年财务报表"
    // 如果你有国际化需求，可以把 "使用情况报表" 和 "财务报表" 也放到 LanguageManager 里
    QString reportTypeName = isUsage ? "使用情况报表" : "财务报表";
    exportBtn->setText(QString("导出%1%2").arg(periodText).arg(reportTypeName));

    // 设置最小尺寸和鼠标手型，让按钮更好看且有点击感
    exportBtn->setMinimumSize(140, 32);
    exportBtn->setCursor(Qt::PointingHandCursor);

    // 完美套用你提供的样式表
    exportBtn->setStyleSheet(R"(
        QPushButton {
            /* 背景与文字 */
            background-color: #F0F4F8;       /* 使用浅灰色代替纯白，以减少对比度并保持和谐 */
            color: #333333;                   /* 深灰色文字，高对比度但不过于刺眼 */

            /* 字体 */
            font-size: 13px;                  /* 清晰可读的字体大小 */
            font-weight: bold;                /* 加粗 */
            font-family: "Microsoft YaHei", "Segoe UI", sans-serif; /* 现代无衬线字体 */

            /* 边框与圆角 */
            border: 1px solid #DDE5ED;        /* 浅灰色细边框，增加定义 */
            border-radius: 6px;               /* 圆角，柔和边缘 */
        }

        /* 鼠标悬停效果 */
        QPushButton:hover {
            background-color: #E1EEF7;        /* 更深一点的浅蓝色，提供交互反馈 */
            color: #333333;                   /* 文字颜色保持为深灰色 */
        }

        /* 按下效果 */
        QPushButton:pressed {
            background-color: #C7DBEC;        /* 再深一点的浅蓝色，模拟按下 */
            color: #333333;                   /* 文字颜色保持为深灰色 */
        }
    )");

    // 使用水平布局将按钮放置在底部靠右的位置（符合主流UI习惯）
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch(); // 左侧放弹簧，把按钮推到右边。如果想居中，可以在 addWidget 后面再加一个 addStretch()
    bottomLayout->addWidget(exportBtn);

    layout->addLayout(bottomLayout);

    QObject::connect(exportBtn, &QPushButton::clicked, [this, isUsage, period]() { // <--- 重点：捕获 period
        // 将当前的 period 传给导出函数！
        if (isUsage) {
            this->exportToCSV(period);
        } else {
            this->exportRevenueToCSV(period);
        }
    });

}

void statements::on_returnBtn_clicked()
{
    adminMenu *adminpage = new adminMenu();
    adminpage->show();
    this->close();
}

void statements::setbackground(const QString &filename)
{
    QPixmap pixmap(filename);
    QSize windowSize = this->size();
    QPixmap scaledPixmap = pixmap.scaled(windowSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette palette = this->palette();
    palette.setBrush(QPalette::Window, QBrush(scaledPixmap));
    this->setPalette(palette);
}

void statements::exportToCSV(ReportPeriod period)
{
    LockManager &lockerManager = LockManager::instance();

    QString fileName = QFileDialog::getSaveFileName(this,
                                                    LanguageManager::instance().tra("exportreport"),
                                                    QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/柜子使用报表.xlsx",
                                                    "Excel 文件 (*.xlsx)");
    if (fileName.isEmpty()) return;

    QXlsx::Document xlsx;

    // ── 通用格式定义 ──────────────────────────────────────────
    // 标题格式（深蓝底白字）
    QXlsx::Format fmtTitle;
    fmtTitle.setFontBold(true);
    fmtTitle.setFontSize(13);
    fmtTitle.setFontColor(QColor("#FFFFFF"));
    fmtTitle.setPatternBackgroundColor(QColor("#1A3A5C"));
    fmtTitle.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtTitle.setVerticalAlignment(QXlsx::Format::AlignVCenter);

    // 元数据格式（浅灰底）
    QXlsx::Format fmtMeta;
    fmtMeta.setFontSize(10);
    fmtMeta.setPatternBackgroundColor(QColor("#F0F4F8"));

    // 表头格式（中蓝底白字加粗）
    QXlsx::Format fmtHeader;
    fmtHeader.setFontBold(true);
    fmtHeader.setFontColor(QColor("#FFFFFF"));
    fmtHeader.setPatternBackgroundColor(QColor("#2E75B6"));
    fmtHeader.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtHeader.setBorderStyle(QXlsx::Format::BorderThin);

    // 数据行（交替色：白/浅蓝）
    QXlsx::Format fmtDataEven;
    fmtDataEven.setPatternBackgroundColor(QColor("#FFFFFF"));
    fmtDataEven.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtDataEven.setBorderStyle(QXlsx::Format::BorderThin);

    QXlsx::Format fmtDataOdd;
    fmtDataOdd.setPatternBackgroundColor(QColor("#DEEAF1"));
    fmtDataOdd.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtDataOdd.setBorderStyle(QXlsx::Format::BorderThin);

    // 合计行格式（橙底加粗）
    QXlsx::Format fmtTotal;
    fmtTotal.setFontBold(true);
    fmtTotal.setPatternBackgroundColor(QColor("#F4B942"));
    fmtTotal.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtTotal.setBorderStyle(QXlsx::Format::BorderThin);

    // 摘要区标题格式（绿底白字）
    QXlsx::Format fmtSummaryHeader;
    fmtSummaryHeader.setFontBold(true);
    fmtSummaryHeader.setFontColor(QColor("#FFFFFF"));
    fmtSummaryHeader.setPatternBackgroundColor(QColor("#375623"));
    fmtSummaryHeader.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    // AI 分析区格式（浅紫底，自动换行）
    QXlsx::Format fmtAI;
    fmtAI.setPatternBackgroundColor(QColor("#EDE7F6"));
    fmtAI.setTextWrap(true);
    fmtAI.setVerticalAlignment(QXlsx::Format::AlignTop);

    // AI 区标题格式
    QXlsx::Format fmtAIHeader;
    fmtAIHeader.setFontBold(true);
    fmtAIHeader.setFontColor(QColor("#FFFFFF"));
    fmtAIHeader.setPatternBackgroundColor(QColor("#512DA8"));
    fmtAIHeader.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    // ── 期间名称 ──────────────────────────────────────────────
    QString periodName = (period == LastWeek) ? LanguageManager::instance().tra("lastweek")
                         : (period == LastMonth) ? LanguageManager::instance().tra("lastmonth")
                                                 : LanguageManager::instance().tra("lastyear");
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    // ── 第1行：报表大标题（合并A1:J1）────────────────────────
    xlsx.mergeCells("A1:J1", fmtTitle);
    xlsx.write("A1", periodName + " 柜子使用情况报表", fmtTitle);
    xlsx.setRowHeight(1, 28);

    // ── 第2行：导出时间 ──────────────────────────────────────
    xlsx.write("A2", "导出时间：" + timestamp, fmtMeta);
    xlsx.mergeCells("A2:J2", fmtMeta);
    xlsx.setRowHeight(2, 18);

    // ── 空行 ─────────────────────────────────────────────────
    int row = 4; // 从第4行开始写表头

    // ── 列宽设置 ─────────────────────────────────────────────
    xlsx.setColumnWidth(1, 12);  // 日期/时间段
    for (int c = 2; c <= 10; c++) xlsx.setColumnWidth(c, 13);

    // ── 表头 ─────────────────────────────────────────────────
    QStringList headers = {"日期/时间段","小型柜","中型柜","大型柜","超大型柜",
                           "日合计","小型占比","中型占比","大型占比","超大型占比"};
    for (int c = 0; c < headers.size(); c++) {
        xlsx.write(row, c + 1, headers[c], fmtHeader);
    }
    xlsx.setRowHeight(row, 22);
    row++;

    // ── 数据写入 ─────────────────────────────────────────────
    int totalSmall = 0, totalMedium = 0, totalBig = 0, totalHuge = 0;
    QList<int> allValues;

    auto pct = [](int v, int total) -> QString {
        return total > 0 ? QString::number(v * 100.0 / total, 'f', 1) + "%" : "0.0%";
    };

    if (period == LastWeek) {
        QMap<QString, WeeklyUsage> usageData = lockerManager.getWeeklyUsageData();
        QMap<QString, QString> dayNames = {
            {"1", LanguageManager::instance().tra("Mon")}, {"2", LanguageManager::instance().tra("Tue")},
            {"3", LanguageManager::instance().tra("Wed")}, {"4", LanguageManager::instance().tra("Thu")},
            {"5", LanguageManager::instance().tra("Fri")}, {"6", LanguageManager::instance().tra("Sat")},
            {"7", LanguageManager::instance().tra("Sun")}
        };
        QStringList dayOrder = {"1","2","3","4","5","6","7"};
        int dataRow = 0;

        for (const QString &day : dayOrder) {
            WeeklyUsage usage = usageData.value(day, WeeklyUsage{0,0,0,0});
            int dayTotal = usage.small + usage.medium + usage.big + usage.huge;
            allValues << dayTotal;

            QXlsx::Format &rowFmt = (dataRow % 2 == 0) ? fmtDataEven : fmtDataOdd;
            xlsx.write(row, 1, dayNames.value(day), rowFmt);
            xlsx.write(row, 2, usage.small,  rowFmt);
            xlsx.write(row, 3, usage.medium, rowFmt);
            xlsx.write(row, 4, usage.big,    rowFmt);
            xlsx.write(row, 5, usage.huge,   rowFmt);
            xlsx.write(row, 6, dayTotal,     rowFmt);
            xlsx.write(row, 7,  pct(usage.small,  dayTotal), rowFmt);
            xlsx.write(row, 8,  pct(usage.medium, dayTotal), rowFmt);
            xlsx.write(row, 9,  pct(usage.big,    dayTotal), rowFmt);
            xlsx.write(row, 10, pct(usage.huge,   dayTotal), rowFmt);

            totalSmall  += usage.small;  totalMedium += usage.medium;
            totalBig    += usage.big;    totalHuge   += usage.huge;
            row++; dataRow++;
        }

        // 合计行
        int grandTotal = totalSmall + totalMedium + totalBig + totalHuge;
        xlsx.write(row, 1, "合计",        fmtTotal);
        xlsx.write(row, 2, totalSmall,    fmtTotal);
        xlsx.write(row, 3, totalMedium,   fmtTotal);
        xlsx.write(row, 4, totalBig,      fmtTotal);
        xlsx.write(row, 5, totalHuge,     fmtTotal);
        xlsx.write(row, 6, grandTotal,    fmtTotal);
        xlsx.write(row, 7,  pct(totalSmall,  grandTotal), fmtTotal);
        xlsx.write(row, 8,  pct(totalMedium, grandTotal), fmtTotal);
        xlsx.write(row, 9,  pct(totalBig,    grandTotal), fmtTotal);
        xlsx.write(row, 10, pct(totalHuge,   grandTotal), fmtTotal);
        xlsx.setRowHeight(row, 22);
        row++;

    } else {
        SizeUsage usage = lockerManager.getUsageStats(period);
        totalSmall = usage.small; totalMedium = usage.medium;
        totalBig   = usage.big;   totalHuge   = usage.huge;
        int grandTotal = totalSmall + totalMedium + totalBig + totalHuge;
        allValues << totalSmall << totalMedium << totalBig << totalHuge;

        xlsx.write(row, 1, periodName,   fmtDataEven);
        xlsx.write(row, 2, totalSmall,   fmtDataEven);
        xlsx.write(row, 3, totalMedium,  fmtDataEven);
        xlsx.write(row, 4, totalBig,     fmtDataEven);
        xlsx.write(row, 5, totalHuge,    fmtDataEven);
        xlsx.write(row, 6, grandTotal,   fmtDataEven);
        xlsx.write(row, 7,  pct(totalSmall,  grandTotal), fmtDataEven);
        xlsx.write(row, 8,  pct(totalMedium, grandTotal), fmtDataEven);
        xlsx.write(row, 9,  pct(totalBig,    grandTotal), fmtDataEven);
        xlsx.write(row, 10, pct(totalHuge,   grandTotal), fmtDataEven);
        row++;
    }

    // ── 数据摘要区 ────────────────────────────────────────────
    row++; // 空行
    xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 10), fmtSummaryHeader);
    xlsx.write(row, 1, "数据摘要", fmtSummaryHeader);
    xlsx.setRowHeight(row, 20);
    row++;

    if (!allValues.isEmpty()) {
        int maxVal = *std::max_element(allValues.begin(), allValues.end());
        int minVal = *std::min_element(allValues.begin(), allValues.end());
        double avgVal = 0;
        for (int v : allValues) avgVal += v;
        avgVal /= allValues.size();

        QXlsx::Format fmtSummaryData;
        fmtSummaryData.setPatternBackgroundColor(QColor("#E8F5E9"));
        fmtSummaryData.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
        fmtSummaryData.setBorderStyle(QXlsx::Format::BorderThin);

        xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 3), fmtSummaryData);
        xlsx.write(row, 1, "最高单日/单项使用量", fmtSummaryData);
        xlsx.mergeCells(QXlsx::CellRange(row, 4, row, 10), fmtSummaryData);  // 数值列一直合并到J
        xlsx.write(row, 4, maxVal, fmtSummaryData);
        row++;

        xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 3), fmtSummaryData);
        xlsx.write(row, 1, "最低单日/单项使用量", fmtSummaryData);
        xlsx.mergeCells(QXlsx::CellRange(row, 4, row, 10), fmtSummaryData);
        xlsx.write(row, 4, minVal, fmtSummaryData);
        row++;

        xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 3), fmtSummaryData);
        xlsx.write(row, 1, "平均使用量", fmtSummaryData);
        xlsx.mergeCells(QXlsx::CellRange(row, 4, row, 10), fmtSummaryData);
        xlsx.write(row, 4, QString::number(avgVal, 'f', 1), fmtSummaryData);
        row++;
    }

    // ── AI 分析区 ─────────────────────────────────────────────
    row++; // 空行
    xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 10), fmtAIHeader);
    xlsx.write(row, 1, "AI Intelligent Analysis（AI 智能运营分析）", fmtAIHeader);
    xlsx.setRowHeight(row, 22);
    row++;

    QString dataForAI = QString("小型柜使用量:%1, 中型柜使用量:%2, 大型柜使用量:%3, 特大型柜使用量:%4")
                            .arg(totalSmall).arg(totalMedium).arg(totalBig).arg(totalHuge);
    QString aiResult = getAIAnalysis(dataForAI, this);

    xlsx.mergeCells(QXlsx::CellRange(row, 1, row + 9, 10), fmtAI);
    xlsx.write(row, 1, aiResult, fmtAI);
    xlsx.setRowHeight(row, 120); // AI文字较多，给足行高
    row += 10;

    // ── 保存 ─────────────────────────────────────────────────
    if (!xlsx.saveAs(fileName)) {
        msgbox *msg = new msgbox(this);
        msg->setstyle(LanguageManager::instance().tra("wrong"), ":/icon/fail.png",
                      LanguageManager::instance().tra("lastusefail"));
        msg->show();
        return;
    }

    msgbox *msg = new msgbox(this);
    msg->setstyle(LanguageManager::instance().tra("success"), ":/icon/success_1.png",
                  LanguageManager::instance().tra("exportto") + fileName);
    msg->show();
}


void statements::exportRevenueToCSV(ReportPeriod period)
{
    LockManager &lockerManager = LockManager::instance();

    QString fileName = QFileDialog::getSaveFileName(this,
                                                    LanguageManager::instance().tra("exportreport"),
                                                    QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/柜子财务收入报表.xlsx",
                                                    "Excel 文件 (*.xlsx)");
    if (fileName.isEmpty()) return;

    QXlsx::Document xlsx;

    // ── 通用格式定义 ──────────────────────────────────────────
    QXlsx::Format fmtTitle;
    fmtTitle.setFontBold(true);
    fmtTitle.setFontSize(13);
    fmtTitle.setFontColor(QColor("#FFFFFF"));
    fmtTitle.setPatternBackgroundColor(QColor("#1A3A5C"));
    fmtTitle.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtTitle.setVerticalAlignment(QXlsx::Format::AlignVCenter);

    QXlsx::Format fmtMeta;
    fmtMeta.setFontSize(10);
    fmtMeta.setPatternBackgroundColor(QColor("#F0F4F8"));

    QXlsx::Format fmtHeader;
    fmtHeader.setFontBold(true);
    fmtHeader.setFontColor(QColor("#FFFFFF"));
    fmtHeader.setPatternBackgroundColor(QColor("#2E75B6"));
    fmtHeader.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtHeader.setBorderStyle(QXlsx::Format::BorderThin);

    QXlsx::Format fmtDataEven;
    fmtDataEven.setPatternBackgroundColor(QColor("#FFFFFF"));
    fmtDataEven.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtDataEven.setBorderStyle(QXlsx::Format::BorderThin);

    QXlsx::Format fmtDataOdd;
    fmtDataOdd.setPatternBackgroundColor(QColor("#DEEAF1"));
    fmtDataOdd.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtDataOdd.setBorderStyle(QXlsx::Format::BorderThin);

    QXlsx::Format fmtTotal;
    fmtTotal.setFontBold(true);
    fmtTotal.setPatternBackgroundColor(QColor("#F4B942"));
    fmtTotal.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    fmtTotal.setBorderStyle(QXlsx::Format::BorderThin);

    QXlsx::Format fmtSummaryHeader;
    fmtSummaryHeader.setFontBold(true);
    fmtSummaryHeader.setFontColor(QColor("#FFFFFF"));
    fmtSummaryHeader.setPatternBackgroundColor(QColor("#375623"));
    fmtSummaryHeader.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    QXlsx::Format fmtAI;
    fmtAI.setPatternBackgroundColor(QColor("#EDE7F6"));
    fmtAI.setTextWrap(true);
    fmtAI.setVerticalAlignment(QXlsx::Format::AlignTop);

    QXlsx::Format fmtAIHeader;
    fmtAIHeader.setFontBold(true);
    fmtAIHeader.setFontColor(QColor("#FFFFFF"));
    fmtAIHeader.setPatternBackgroundColor(QColor("#512DA8"));
    fmtAIHeader.setHorizontalAlignment(QXlsx::Format::AlignHCenter);

    // ── 期间名称 ──────────────────────────────────────────────
    QString periodName = (period == LastWeek) ? LanguageManager::instance().tra("lastweek")
                         : (period == LastMonth) ? LanguageManager::instance().tra("lastmonth")
                                                 : LanguageManager::instance().tra("lastyear");
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");

    // ── 第1行：报表大标题 ─────────────────────────────────────
    xlsx.mergeCells("A1:J1", fmtTitle);
    xlsx.write("A1", periodName + " 柜子财务收入报表", fmtTitle);
    xlsx.setRowHeight(1, 28);

    // ── 第2行：导出时间 ──────────────────────────────────────
    xlsx.mergeCells("A2:J2", fmtMeta);
    xlsx.write("A2", "导出时间：" + timestamp, fmtMeta);
    xlsx.setRowHeight(2, 18);

    // ── 列宽设置 ─────────────────────────────────────────────
    xlsx.setColumnWidth(1, 12);
    for (int c = 2; c <= 10; c++) xlsx.setColumnWidth(c, 13);

    int row = 4;

    // ── 表头 ─────────────────────────────────────────────────
    QStringList headers = {"日期/时间段","小型柜收入","中型柜收入","大型柜收入","超大型柜收入",
                           "日合计","小型占比","中型占比","大型占比","超大型占比"};
    for (int c = 0; c < headers.size(); c++) {
        xlsx.write(row, c + 1, headers[c], fmtHeader);
    }
    xlsx.setRowHeight(row, 22);
    row++;

    // ── 数据写入 ─────────────────────────────────────────────
    double totalSmall = 0, totalMedium = 0, totalBig = 0, totalHuge = 0;
    QList<double> allValues;

    auto pct = [](double v, double total) -> QString {
        return total > 0 ? QString::number(v * 100.0 / total, 'f', 1) + "%" : "0.0%";
    };
    auto fmt2 = [](double v) -> QString {
        return QString::number(v, 'f', 2);
    };

    if (period == LastWeek) {
        QMap<QString, DailyRevenue> revenueData = lockerManager.getWeeklyRevenueData();
        QMap<QString, QString> dayNames = {
            {"1", LanguageManager::instance().tra("Mon")}, {"2", LanguageManager::instance().tra("Tue")},
            {"3", LanguageManager::instance().tra("Wed")}, {"4", LanguageManager::instance().tra("Thu")},
            {"5", LanguageManager::instance().tra("Fri")}, {"6", LanguageManager::instance().tra("Sat")},
            {"7", LanguageManager::instance().tra("Sun")}
        };
        QStringList dayOrder = {"1","2","3","4","5","6","7"};
        int dataRow = 0;

        for (const QString &day : dayOrder) {
            DailyRevenue rev = revenueData.value(day, DailyRevenue{0,0,0,0,0});
            double dayTotal = rev.smallRevenue + rev.mediumRevenue + rev.bigRevenue + rev.hugeRevenue;
            allValues << dayTotal;

            QXlsx::Format &rowFmt = (dataRow % 2 == 0) ? fmtDataEven : fmtDataOdd;
            xlsx.write(row, 1,  dayNames.value(day),           rowFmt);
            xlsx.write(row, 2,  fmt2(rev.smallRevenue),        rowFmt);
            xlsx.write(row, 3,  fmt2(rev.mediumRevenue),       rowFmt);
            xlsx.write(row, 4,  fmt2(rev.bigRevenue),          rowFmt);
            xlsx.write(row, 5,  fmt2(rev.hugeRevenue),         rowFmt);
            xlsx.write(row, 6,  fmt2(dayTotal),                rowFmt);
            xlsx.write(row, 7,  pct(rev.smallRevenue,  dayTotal), rowFmt);
            xlsx.write(row, 8,  pct(rev.mediumRevenue, dayTotal), rowFmt);
            xlsx.write(row, 9,  pct(rev.bigRevenue,    dayTotal), rowFmt);
            xlsx.write(row, 10, pct(rev.hugeRevenue,   dayTotal), rowFmt);

            totalSmall  += rev.smallRevenue;  totalMedium += rev.mediumRevenue;
            totalBig    += rev.bigRevenue;    totalHuge   += rev.hugeRevenue;
            row++; dataRow++;
        }

        // 合计行
        double grandTotal = totalSmall + totalMedium + totalBig + totalHuge;
        xlsx.write(row, 1,  "合计",                          fmtTotal);
        xlsx.write(row, 2,  fmt2(totalSmall),                fmtTotal);
        xlsx.write(row, 3,  fmt2(totalMedium),               fmtTotal);
        xlsx.write(row, 4,  fmt2(totalBig),                  fmtTotal);
        xlsx.write(row, 5,  fmt2(totalHuge),                 fmtTotal);
        xlsx.write(row, 6,  fmt2(grandTotal),                fmtTotal);
        xlsx.write(row, 7,  pct(totalSmall,  grandTotal),    fmtTotal);
        xlsx.write(row, 8,  pct(totalMedium, grandTotal),    fmtTotal);
        xlsx.write(row, 9,  pct(totalBig,    grandTotal),    fmtTotal);
        xlsx.write(row, 10, pct(totalHuge,   grandTotal),    fmtTotal);
        xlsx.setRowHeight(row, 22);
        row++;

    } else {
        SizeRevenue rev = lockerManager.getRevenueStats(period);
        totalSmall = rev.small; totalMedium = rev.medium;
        totalBig   = rev.big;   totalHuge   = rev.huge;
        double grandTotal = totalSmall + totalMedium + totalBig + totalHuge;
        allValues << totalSmall << totalMedium << totalBig << totalHuge;

        xlsx.write(row, 1,  periodName,                      fmtDataEven);
        xlsx.write(row, 2,  fmt2(totalSmall),                fmtDataEven);
        xlsx.write(row, 3,  fmt2(totalMedium),               fmtDataEven);
        xlsx.write(row, 4,  fmt2(totalBig),                  fmtDataEven);
        xlsx.write(row, 5,  fmt2(totalHuge),                 fmtDataEven);
        xlsx.write(row, 6,  fmt2(grandTotal),                fmtDataEven);
        xlsx.write(row, 7,  pct(totalSmall,  grandTotal),    fmtDataEven);
        xlsx.write(row, 8,  pct(totalMedium, grandTotal),    fmtDataEven);
        xlsx.write(row, 9,  pct(totalBig,    grandTotal),    fmtDataEven);
        xlsx.write(row, 10, pct(totalHuge,   grandTotal),    fmtDataEven);
        row++;
    }

    // ── 数据摘要区 ────────────────────────────────────────────
    row++;
    xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 10), fmtSummaryHeader);
    xlsx.write(row, 1, "数据摘要", fmtSummaryHeader);
    xlsx.setRowHeight(row, 20);
    row++;

    if (!allValues.isEmpty()) {
        double maxVal = *std::max_element(allValues.begin(), allValues.end());
        double minVal = *std::min_element(allValues.begin(), allValues.end());
        double avgVal = 0;
        for (double v : allValues) avgVal += v;
        avgVal /= allValues.size();

        QXlsx::Format fmtSummaryData;
        fmtSummaryData.setPatternBackgroundColor(QColor("#E8F5E9"));
        fmtSummaryData.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
        fmtSummaryData.setBorderStyle(QXlsx::Format::BorderThin);

        xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 3), fmtSummaryData);
        xlsx.write(row, 1, "最高单日/单项收入", fmtSummaryData);
        xlsx.mergeCells(QXlsx::CellRange(row, 4, row, 10), fmtSummaryData);
        xlsx.write(row, 4, fmt2(maxVal) + " 元", fmtSummaryData);
        row++;

        xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 3), fmtSummaryData);
        xlsx.write(row, 1, "最低单日/单项收入", fmtSummaryData);
        xlsx.mergeCells(QXlsx::CellRange(row, 4, row, 10), fmtSummaryData);
        xlsx.write(row, 4, fmt2(minVal) + " 元", fmtSummaryData);
        row++;

        xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 3), fmtSummaryData);
        xlsx.write(row, 1, "平均收入", fmtSummaryData);
        xlsx.mergeCells(QXlsx::CellRange(row, 4, row, 10), fmtSummaryData);
        xlsx.write(row, 4, fmt2(avgVal) + " 元", fmtSummaryData);
        row++;
    }

    // ── AI 分析区 ─────────────────────────────────────────────
    row++;
    xlsx.mergeCells(QXlsx::CellRange(row, 1, row, 10), fmtAIHeader);
    xlsx.write(row, 1, "AI Financial Analysis（AI 财务智能分析）", fmtAIHeader);
    xlsx.setRowHeight(row, 22);
    row++;

    QString dataForAI = QString("小型柜收入:%1元, 中型柜收入:%2元, 大型柜收入:%3元, 特大型柜收入:%4元")
                            .arg(totalSmall).arg(totalMedium).arg(totalBig).arg(totalHuge);
    QString aiResult = getAIAnalysis(dataForAI, this);

    xlsx.mergeCells(QXlsx::CellRange(row, 1, row + 9, 10), fmtAI);
    xlsx.write(row, 1, aiResult, fmtAI);
    xlsx.setRowHeight(row, 120);
    row += 10;

    // ── 保存 ─────────────────────────────────────────────────
    if (!xlsx.saveAs(fileName)) {
        msgbox *msg = new msgbox(this);
        msg->setstyle(LanguageManager::instance().tra("wrong"), ":/icon/fail.png",
                      LanguageManager::instance().tra("lastusefail"));
        msg->show();
        return;
    }

    msgbox *msg = new msgbox(this);
    msg->setstyle(LanguageManager::instance().tra("success"), ":/icon/success_1.png",
                  LanguageManager::instance().tra("exportto") + fileName);
    msg->show();
}

QString statements::getAIAnalysis(const QString& tableDataStr, QWidget* parent) {
    QProgressDialog progress("AI 正在深度分析数据中，请稍候...", "取消", 0, 0, parent);
    progress.setWindowTitle("智能分析");
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.show();

    QNetworkAccessManager manager;
    QUrl url("https://open.bigmodel.cn/api/paas/v4/chat/completions");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", "Bearer 8cdf93d9684640bf8579b215875d1d5c.iBHQWjodR9XpVt5w");

    // 改为分点输出的 prompt
    QString systemPrompt =
        "你是一个专业的柜子运营数据分析师。请根据用户提供的数据，严格按照以下三个部分分点输出，每部分不超过80字：\n"
        "【趋势分析】：描述哪种柜子使用量/收入最高或最低，整体趋势如何。\n"
        "【运营建议】：给出1-2条具体可执行的建议。\n"
        "【总结】：用一句话概括本期整体运营状况。";

    QJsonArray messages;
    QJsonObject systemMsg; systemMsg["role"] = "system"; systemMsg["content"] = systemPrompt;
    messages.append(systemMsg);
    QJsonObject userMsg; userMsg["role"] = "user"; userMsg["content"] = "本次报表数据如下：\n" + tableDataStr;
    messages.append(userMsg);

    QJsonObject json;
    json["model"] = "glm-4-flash";
    json["messages"] = messages;

    QNetworkReply* reply = manager.post(request, QJsonDocument(json).toJson());
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&progress, &QProgressDialog::canceled, [&]() { reply->abort(); });
    loop.exec();

    if (reply->error() != QNetworkReply::NoError) {
        QString err = reply->errorString();
        reply->deleteLater();
        return "【AI 分析中断或失败】" + err;
    }

    QByteArray response = reply->readAll();
    reply->deleteLater();
    QJsonDocument doc = QJsonDocument::fromJson(response);
    QJsonArray choices = doc.object()["choices"].toArray();
    if (!choices.isEmpty()) {
        return choices[0].toObject()["message"].toObject()["content"].toString();
    }
    return "【AI 未能生成有效的分析结论】";
}
