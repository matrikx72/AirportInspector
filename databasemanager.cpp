#include "databasemanager.h"
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent)
{
}

DatabaseManager::~DatabaseManager()
{
    if (db.isOpen()) {
        db.close();
    }
    // Удаляем соединение, чтобы при перезапуске не было конфликтов имен
    if (db.isValid()) {
        QString connectionName = db.connectionName();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(connectionName);
    }
}

void DatabaseManager::connectToDatabase()
{
    attemptConnection();
}

void DatabaseManager::attemptConnection()
{
    // Удаляем старое соединение, если оно было
    if (QSqlDatabase::contains("qt_sql_default_connection")) {
        db = QSqlDatabase::database("qt_sql_default_connection");
    } else {
        db = QSqlDatabase::addDatabase("QPSQL", "qt_sql_default_connection");
    }

    // Данные из Таблицы 1 спецификации
    db.setHostName("981757-ca08998.tmweb.ru");
    db.setPort(5432);
    db.setDatabaseName("demo");
    db.setUserName("netology_usr_cpp");
    db.setPassword("CppNeto3");

    if (db.open()) {
        qDebug() << "Успешное подключение к БД!";
        emit connectionSuccess();
    } else {
        QString error = db.lastError().text();
        qDebug() << "Ошибка подключения:" << error;

        // Показываем окно с ошибкой
        QMessageBox::critical(nullptr, "Ошибка подключения",
                              "Не удалось подключиться к БД:\n" + error +
                              "\n\nПовторная попытка через 5 секунд...");

        emit connectionFailed(error);

        // Повторная попытка через 5 секунд
        QTimer::singleShot(5000, this, &DatabaseManager::attemptConnection);
    }
}

QSqlDatabase DatabaseManager::getDatabase() const
{
    return db;
}
