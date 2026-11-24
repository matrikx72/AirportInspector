#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QTimer>

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();

    // Метод для запуска процесса подключения
    void connectToDatabase();

    // Метод для получения указателя на БД (пригодится для запросов)
    QSqlDatabase getDatabase() const;

signals:
    // Сигналы, чтобы главное окно знало о статусе
    void connectionSuccess();
    void connectionFailed(const QString &errorMessage);

private slots:
    void attemptConnection(); // Внутренний слот для попытки подключения

private:
    QSqlDatabase db;
};

#endif // DATABASEMANAGER_H
