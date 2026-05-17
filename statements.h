#ifndef STATEMENTS_H
#define STATEMENTS_H
#include <QTableWidget>
#include <QPieSeries>
#include <QPieSlice>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QWidget>

#include "common_types.h"
namespace Ui {
class statements;
}

class statements : public QWidget
{
    Q_OBJECT

public:
    explicit statements(QWidget *parent = nullptr);

    void updateUI();

    //void createChart();

    void setbackground(const QString &filename);

    void exportToCSV(ReportPeriod period);

    void exportRevenueToCSV(ReportPeriod period);

    //void createRevenueChart();
    void createUsageTabs();
    void createRevenueTabs();
    QString getAIAnalysis(const QString& tableDataStr, QWidget* parent = nullptr);
    void createPeriodChart(QVBoxLayout* layout, ReportPeriod period, bool isUsage);
    ~statements();

private slots:
    void on_userreportBtn_clicked();

    void on_moneyreportBtn_clicked();

    void on_OperationreportBtn_clicked();


    void on_returnBtn_clicked();


private:
    Ui::statements *ui;

    int currentPage = 0;
};

#endif // STATEMENTS_H
