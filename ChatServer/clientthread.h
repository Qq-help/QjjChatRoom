#ifndef CLIENTTHREAD_H
#define CLIENTTHREAD_H

#include <QThread>
#include <QTcpSocket>
#include <QJsonObject>
#include <QJsonDocument>

class ClientThread : public QThread
{
    Q_OBJECT
public:
    explicit ClientThread(qintptr socketDescriptor, QObject *parent = nullptr);
    void run() override;

    // 添加公共访问方法
    QString getClientName() const { return clientName; }
    QTcpSocket* getSocket() const { return socket; }

signals:
    void messageReceived(QString, QString); // 消息内容，发送者昵称
    void clientConnected(QString);
    void clientDisconnected(QString);
    void errorOccurred(QTcpSocket::SocketError);

public slots:
    void sendMessage(QString message, QString receiver = "all");

private slots:
    void readyRead();
    void disconnected();

private:
    qintptr socketDescriptor;
    QTcpSocket *socket;
    QString clientName;
};

#endif // CLIENTTHREAD_H
