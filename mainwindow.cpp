#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "statisticsdialog.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDate>
#include <QButtonGroup>
#include <QDebug>
#include <QHeaderView>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , dbManager(new DatabaseManager(this))
{
    ui->setupUi(this);
    // 1. Создаем левую часть (Таблица)
    ui->tableWidgetFlights->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->tableWidgetFlights->setAlternatingRowColors(true);

    // 2. Создаем правую панель (Вертикальный список)
    QVBoxLayout *rightPanel = new QVBoxLayout();

    // Подпись и выпадающий список аэропортов
    rightPanel->addWidget(new QLabel("Аэропорт:", this));
    rightPanel->addWidget(ui->comboBoxAirports);
    rightPanel->addSpacing(15);

    // Выбор направления (Вылет/Прилет)
    rightPanel->addWidget(ui->radioButtonDeparture);
    rightPanel->addWidget(ui->radioButtonArrival);
    rightPanel->addSpacing(15);

    // Выбор даты
    rightPanel->addWidget(new QLabel("Дата:", this));
    rightPanel->addWidget(ui->dateEdit);
    rightPanel->addSpacing(25);

    // Кнопки
    rightPanel->addWidget(ui->pushButtonShowFlights);
    rightPanel->addWidget(ui->pushButtonStatistics);

    // Пружина, чтобы элементы прижались к верху, а пустота осталась внизу
    rightPanel->addStretch();

    // 3. Создаем главную компоновку (Горизонтально: Таблица слева, Панель справа)
    QHBoxLayout *mainLayout = new QHBoxLayout(ui->centralwidget);
    mainLayout->addWidget(ui->tableWidgetFlights, 3); // Таблица занимает 3/4 ширины
    mainLayout->addLayout(rightPanel, 1);             // Панель занимает 1/4 ширины

    labelStatus = new QLabel("Подключение...", this);
    labelStatus->setStyleSheet("color: #7A8B94; font-weight: bold;");
        statusBar()->addWidget(labelStatus);

    ui->dateEdit->setDateRange(QDate(2016, 8, 15), QDate(2017, 9, 14));
    ui->dateEdit->setDate(QDate(2016, 8, 15));

        //Ограничение выбора только одного направления
    directionGroup = new QButtonGroup(this);
    directionGroup->addButton(ui->radioButtonDeparture);
    directionGroup->addButton(ui->radioButtonArrival);
    ui->radioButtonDeparture->setChecked(true);

    // Подключаем сигналы от менеджера БД к слотам окна
    connect(dbManager, &DatabaseManager::connectionSuccess, this, &MainWindow::onDatabaseConnected);
    connect(dbManager, &DatabaseManager::connectionFailed, this, &MainWindow::onDatabaseConnectionFailed);

    // Запускаем подключение при старте
    dbManager->connectToDatabase();
    connect(ui->pushButtonShowFlights, &QPushButton::clicked, this, &MainWindow::onShowFlightsClicked);
    connect(ui->pushButtonStatistics, &QPushButton::clicked, this, [this]() {
        QString code = ui->comboBoxAirports->currentData().toString();
        QString name = ui->comboBoxAirports->currentText();

        // ФТ15: Блокируем главное окно
        this->setEnabled(false);

        StatisticsDialog dialog(code, name, this);
        dialog.exec();


        this->setEnabled(true);
    });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onDatabaseConnected()
{

    labelStatus->setText("Подключено");
       labelStatus->setStyleSheet("color: #28a745; font-weight: bold;");
       loadAirports();
}

void MainWindow::onDatabaseConnectionFailed(QString error)
{
    labelStatus->setText("Отключено");
        labelStatus->setStyleSheet("color: #dc3545; font-weight: bold;");
}
void MainWindow::loadAirports()
{
    QSqlDatabase db = dbManager->getDatabase();
    QSqlQuery query(db);

    // Запрос из Приложения А спецификации
    QString sql = "SELECT airport_name->>'ru' as airport_name_ru, airport_code "
                  "FROM bookings.airports_data ORDER BY airport_name_ru";

    if (query.exec(sql)) {
        ui->comboBoxAirports->clear();

        while (query.next()) {
            QString name = query.value("airport_name_ru").toString();
            QString code = query.value("airport_code").toString();

            ui->comboBoxAirports->addItem(name, code);
        }

        // ФТ4: Разблокируем кнопки, так как список получен
        ui->pushButtonShowFlights->setEnabled(true);
        ui->pushButtonStatistics->setEnabled(true);

        qDebug() << "Загружено аэропортов:" << ui->comboBoxAirports->count();
    } else {
        qDebug() << "Ошибка SQL:" << query.lastError().text();
        QMessageBox::critical(this, "Ошибка БД",
            "Не удалось загрузить список аэропортов:\n" + query.lastError().text());
    }
}
void MainWindow::onShowFlightsClicked()
{
    // 1. Получаем код аэропорта из скрытых данных комбобокса
    QString airportCode = ui->comboBoxAirports->currentData().toString();
    if (airportCode.isEmpty()) return;

    // 2. Получаем выбранную дату в формате SQL (YYYY-MM-DD)
    QString selectedDate = ui->dateEdit->date().toString("yyyy-MM-dd");

    // 3. Определяем направление
    bool isDeparture = ui->radioButtonDeparture->isChecked();

    QSqlQuery query(dbManager->getDatabase());
    QString sql;

    if (isDeparture) {
        // Запрос для вылетающих (ФТ11)
        sql = "SELECT flight_no, scheduled_departure, ad.airport_name->>'ru' as dest_name "
              "FROM bookings.flights f "
              "JOIN bookings.airports_data ad ON ad.airport_code = f.arrival_airport "
              "WHERE f.departure_airport = :code "
              "AND f.scheduled_departure::date = :date "
              "ORDER BY scheduled_departure";

        // Настраиваем таблицу под вылеты
        ui->tableWidgetFlights->setColumnCount(3);
        ui->tableWidgetFlights->setHorizontalHeaderLabels({"Номер рейса", "Время вылета", "Аэропорт назначения"});
    } else {
        // Запрос для прилетающих (ФТ12)
        sql = "SELECT flight_no, scheduled_arrival, ad.airport_name->>'ru' as dest_name "
              "FROM bookings.flights f "
              "JOIN bookings.airports_data ad ON ad.airport_code = f.departure_airport "
              "WHERE f.arrival_airport = :code "
              "AND f.scheduled_arrival::date = :date "
              "ORDER BY scheduled_arrival";

        // Настраиваем таблицу под прилеты (по спецификации колонки называются так же, но данные другие)
        ui->tableWidgetFlights->setColumnCount(3);
        ui->tableWidgetFlights->setHorizontalHeaderLabels({"Номер рейса", "Время прилета", "Аэропорт отправления"});
    }

    // Используем prepare/bindValue для защиты от SQL-инъекций
    query.prepare(sql);
    query.bindValue(":code", airportCode);
    query.bindValue(":date", selectedDate);

    if (query.exec()) {
        ui->tableWidgetFlights->setRowCount(0); // Очищаем таблицу
        int row = 0;

        while (query.next()) {
            ui->tableWidgetFlights->insertRow(row);

            // Данные из запроса
            QString flightNo = query.value("flight_no").toString();
            QString timeStr = query.value(isDeparture ? "scheduled_departure" : "scheduled_arrival").toDateTime().toString("HH:mm");
            QString destName = query.value("dest_name").toString();

            ui->tableWidgetFlights->setItem(row, 0, new QTableWidgetItem(flightNo));
            ui->tableWidgetFlights->setItem(row, 1, new QTableWidgetItem(timeStr));
            ui->tableWidgetFlights->setItem(row, 2, new QTableWidgetItem(destName));

            row++;
        }

        // Растягиваем столбцы по ширине таблицы
        ui->tableWidgetFlights->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

        if (row == 0) {
            QMessageBox::information(this, "Информация", "На выбранную дату рейсов не найдено.");
        }
    } else {
        QMessageBox::critical(this, "Ошибка SQL", "Не удалось получить рейсы:\n" + query.lastError().text());
    }
}

