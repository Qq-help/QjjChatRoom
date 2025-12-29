#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMap>
#include <QSet>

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
    void on_btStartStop_clicked();
    void newConnection();
    void clientReadyRead();
    void clientDisconnected();

private:
    Ui::MainWindow *ui;
    QTcpServer *server;
    QMap<QTcpSocket*, QString> clients; // socket -> username
    bool isServerRunning;

    void logMessage(QString msg);
    void broadcastUserList();
    void broadcastMessage(QString sender, QString message);
    void sendToClient(QTcpSocket *socket, const QJsonObject &obj);
};

#endif // MAINWINDOW_H
