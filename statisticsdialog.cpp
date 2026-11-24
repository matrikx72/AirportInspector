#include "statisticsdialog.h"
#include "ui_statisticsdialog.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDateTime>
#include <QComboBox>
#include <QtCharts/QBarSet>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QValueAxis>
#include <QPainter>

QT_USE_NAMESPACE

StatisticsDialog::StatisticsDialog(const QString &airportCode, const QString &airportName, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::StatisticsDialog)
    , currentAirportCode(airportCode)
{
    ui->setupUi(this);

    // Отображаем название аэропорта
    ui->labelAirportName->setText("Загруженность аэропорта: " + airportName);

    // Настраиваем годовой график
    yearlyChart = new QChart();
    yearlyChart->setTitle("Статистика за год");
    yearlyChartView = new QChartView(yearlyChart);
    yearlyChartView->setRenderHint(QPainter::Antialiasing);
    QVBoxLayout *yearLayout = new QVBoxLayout(ui->tabWidget->widget(0));
       yearLayout->addWidget(yearlyChartView);
     // Добавляем на первую вкладку

    // Настраиваем месячный график
    monthlyChart = new QChart();
    monthlyChart->setTitle("Статистика за месяц");
    monthlyChartView = new QChartView(monthlyChart);
    monthlyChartView->setRenderHint(QPainter::Antialiasing);
    QVBoxLayout *monthLayout = qobject_cast<QVBoxLayout*>(ui->tabWidget->widget(1)->layout());
    if (monthLayout) {
        monthLayout->addWidget(monthlyChartView);
    } // Добавляем на вторую вкладку

    // Создаем выпадающий список месяцев (ФТ19)


    // Загрузка начальных данных
    loadYearlyStats();
    loadMonthlyStats(1); // По умолчанию Январь (ФТ21)

    // Подключение сигналов

    connect(ui->comboBoxMonths, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &StatisticsDialog::onMonthChanged);
      connect(ui->pushButtonClose, &QPushButton::clicked, this, &StatisticsDialog::onCloseClicked);
}

StatisticsDialog::~StatisticsDialog()
{
    delete ui;
}

void StatisticsDialog::onCloseClicked()
{
    this->accept();
}

void StatisticsDialog::onMonthChanged(int index)
{
    loadMonthlyStats(index + 1);
}

void StatisticsDialog::loadYearlyStats()
{
    QSqlQuery query;
    // Запрос из Приложения А: Общая статистика за год
    query.prepare("SELECT count(flight_no), date_trunc('month', scheduled_departure) as m "
                  "FROM bookings.flights f "
                  "WHERE (scheduled_departure::date > date('2016-08-31') AND scheduled_departure::date <= date('2017-08-31')) "
                  "AND ( departure_airport = :code or arrival_airport = :code ) "
                  "GROUP BY m ORDER BY m");
    query.bindValue(":code", currentAirportCode);

    if (!query.exec()) return;

    QBarSeries *series = new QBarSeries();
    QBarSet *set = new QBarSet("Рейсы");
    QStringList categories;

    while (query.next()) {
        *set << query.value(0).toInt();
        QDateTime dt = query.value(1).toDateTime();
        categories << dt.toString("MMM yyyy");
    }

    series->append(set);
    yearlyChart->removeAllSeries();
    yearlyChart->addSeries(series);

    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    axisX->setLabelsAngle(-45);
    yearlyChart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("Количество рейсов");
    axisY->setLabelFormat("%.0f");
    axisY->setTickCount(5);
    yearlyChart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);
}

void StatisticsDialog::loadMonthlyStats(int month)
{
    QSqlQuery query;

    query.prepare("SELECT count(flight_no), date_trunc('day', scheduled_departure) as d "
                  "FROM bookings.flights f "
                  "WHERE (scheduled_departure::date > date('2016-08-31') AND scheduled_departure::date <= date('2017-08-31')) "
                  "AND ( departure_airport = :code or arrival_airport = :code ) "
                  "AND EXTRACT(MONTH FROM scheduled_departure) = :month "
                  "GROUP BY d ORDER BY d");
    query.bindValue(":code", currentAirportCode);
    query.bindValue(":month", month);

    if (!query.exec()) {
        qDebug() << query.lastError().text();
        return;
    }

    // 1. Очищаем график от старых серий и осей
    monthlyChart->removeAllSeries();
    for (QAbstractAxis *axis : monthlyChart->axes()) {
        monthlyChart->removeAxis(axis);
        delete axis;
    }

    // 2. Создаем новую серию и заполняем её данными
    monthlySeries = new QLineSeries();
    monthlySeries->setName("Количество рейсов");

    while (query.next()) {
        int count = query.value(0).toInt();
        QDateTime dt = query.value(1).toDateTime();
        int dayOfMonth = dt.date().day();
        monthlySeries->append(dayOfMonth, count);
    }

    // 3. Добавляем серию на график
    monthlyChart->addSeries(monthlySeries);

    // 4. Создаем и привязываем оси
    QValueAxis *axisX = new QValueAxis();
    axisX->setTitleText("День месяца");
    axisX->setLabelFormat("%d");
    axisX->setTickCount(11);
    axisX->setRange(1, 31);
    monthlyChart->addAxis(axisX, Qt::AlignBottom);
    monthlySeries->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("Количество рейсов");
    axisY->setLabelFormat("%d");
    axisY->setTickCount(6);
    monthlyChart->addAxis(axisY, Qt::AlignLeft);
    monthlySeries->attachAxis(axisY);
}
