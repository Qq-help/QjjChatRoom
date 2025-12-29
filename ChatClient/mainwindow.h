#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QJsonObject>
#include <QJsonDocument>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btLogin_clicked();
    void on_btSave_clicked();
    void on_btLogout_clicked();
    void onSocketReadyRead();
    void onSocketConnected();
    void onSocketDisconnected();

private:
    Ui::MainWindow *ui;
    QTcpSocket *socket;
    QString userName;
};

#endif // MAINWINDOW_H
