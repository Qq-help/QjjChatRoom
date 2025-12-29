#ifndef CLIENTHANDLER_H
#define CLIENTHANDLER_H

#include <QObject>
#include <QTcpSocket>
#include <QString>

class MainWindow;  // 前向声明

class ClientHandler : public QObject
{
    Q_OBJECT

public:
    ClientHandler(QTcpSocket *socket, QObject *parent = nullptr);
    ~ClientHandler();

    QTcpSocket* getSocket() const { return clientSocket; }

signals:
    void messageReceived(QTcpSocket *client, const QString &message);
    void disconnected(QTcpSocket *client);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *clientSocket;
};

#endif // CLIENTHANDLER_H
