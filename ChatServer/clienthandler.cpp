#include "clienthandler.h"
#include <QDebug>

ClientHandler::ClientHandler(QTcpSocket *socket, QObject *parent)
    : QObject(parent), clientSocket(socket)
{
    if (clientSocket) {
        connect(clientSocket, &QTcpSocket::readyRead, this, &ClientHandler::onReadyRead);
        connect(clientSocket, &QTcpSocket::disconnected, this, &ClientHandler::onDisconnected);
        qDebug() << "ClientHandler created for socket:" << clientSocket;
    }
}

ClientHandler::~ClientHandler()
{
    qDebug() << "ClientHandler destroyed";
}

void ClientHandler::onReadyRead()
{
    if (!clientSocket) return;

    while (clientSocket->bytesAvailable() > 0) {
        QByteArray data = clientSocket->readAll();
        QString message = QString::fromUtf8(data);

        qDebug() << "Received message:" << message;
        emit messageReceived(clientSocket, message);
    }
}

void ClientHandler::onDisconnected()
{
    qDebug() << "Socket disconnected:" << clientSocket;
    emit disconnected(clientSocket);
}
