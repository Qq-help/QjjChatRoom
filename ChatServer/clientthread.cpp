#include "clientthread.h"
#include <QDebug>
#include <QDateTime>

ClientThread::ClientThread(qintptr socketDescriptor, QObject *parent)
    : QThread(parent), socketDescriptor(socketDescriptor), socket(nullptr)
{
}

void ClientThread::run()
{
    socket = new QTcpSocket();
    if (!socket->setSocketDescriptor(socketDescriptor)) {
        emit errorOccurred(socket->error());
        return;
    }

    connect(socket, &QTcpSocket::readyRead, this, &ClientThread::readyRead);
    connect(socket, &QTcpSocket::disconnected, this, &ClientThread::disconnected);

    exec();
}

void ClientThread::readyRead()
{
    QByteArray data = socket->readAll();
    qDebug() << "服务器收到客户端" << clientName << "的数据:" << data;

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (!doc.isNull() && doc.isObject()) {
        QJsonObject obj = doc.object();
        QString type = obj["type"].toString();
        qDebug() << "消息类型:" << type;

        if (type == "login") {
            QString username = obj["username"].toString();
            if (!username.isEmpty()) {
                clientName = username;
                qDebug() << "用户登录成功:" << clientName;
                emit clientConnected(clientName);
            }
        } else if (type == "message") {
            QString msg = obj["message"].toString();
            qDebug() << "收到消息:" << msg << "来自:" << clientName;
            emit messageReceived(msg, clientName);
        } else if (type == "logout") {
            qDebug() << "用户请求退出:" << clientName;
            emit clientDisconnected(clientName);
            // 断开连接
            socket->disconnectFromHost();
        }
    }
}

void ClientThread::disconnected()
{
    qDebug() << "客户端断开连接:" << clientName;

    // 确保发送断开连接信号
    if (!clientName.isEmpty()) {
        emit clientDisconnected(clientName);
    }

    // 清理socket
    if (socket) {
        socket->close();
        socket->deleteLater();
        socket = nullptr;
    }

    quit();
}

void ClientThread::sendMessage(QString message, QString sender)
{
    if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
        return;
    }

    QJsonObject obj;
    obj["type"] = "message";
    obj["sender"] = sender;  // 确保传递发送者名称
    obj["message"] = message;

    QJsonDocument doc(obj);
    QByteArray data = doc.toJson();

    qDebug() << "客户端" << clientName << "发送消息:" << data;
    qint64 bytesWritten = socket->write(data);

    if (bytesWritten == -1) {
        qDebug() << "发送失败:" << socket->errorString();
    } else {
        socket->flush();
    }
}
