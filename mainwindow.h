#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QButtonGroup>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "databasemanager.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onDatabaseConnected();
    void onDatabaseConnectionFailed(QString error);
    void loadAirports();
    void onShowFlightsClicked();

private:
    Ui::MainWindow *ui;
    DatabaseManager *dbManager;
    QLabel *labelStatus;
    QButtonGroup *directionGroup;
};
#endif // MAINWINDOW_H
