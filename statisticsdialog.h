#ifndef STATISTICSDIALOG_H
#define STATISTICSDIALOG_H

#include <QDialog>
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QLineSeries>

QT_USE_NAMESPACE

namespace Ui {
class StatisticsDialog;
}

class StatisticsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StatisticsDialog(const QString &airportCode, const QString &airportName, QWidget *parent = nullptr);
    ~StatisticsDialog();

private slots:
    void onCloseClicked();
    void onMonthChanged(int index);
    void loadYearlyStats();
    void loadMonthlyStats(int month);

private:
    Ui::StatisticsDialog *ui;
    QString currentAirportCode;

    // Элементы для графиков
    QChartView *yearlyChartView;
    QChartView *monthlyChartView;
    QChart *yearlyChart;
    QChart *monthlyChart;
    QLineSeries *monthlySeries;
};

#endif // STATISTICSDIALOG_H
