#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , server(new QTcpServer(this))
    , isServerRunning(false)
{
    ui->setupUi(this);
    connect(server, &QTcpServer::newConnection, this, &MainWindow::newConnection);
    ui->btStartStop->setText("启动服务器");
    logMessage("服务器就绪，等待启动...");
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btStartStop_clicked()
{
    if (!isServerRunning) {
        if (server->listen(QHostAddress::Any, 12345)) {
            isServerRunning = true;
            ui->btStartStop->setText("停止服务器");
            logMessage("服务器启动成功，监听端口：12345");
        } else {
            logMessage("服务器启动失败：" + server->errorString());
        }
    } else {
        // 断开所有客户端
        for (auto socket : clients.keys()) {
            socket->disconnectFromHost();
        }
        server->close();
        isServerRunning = false;
        ui->btStartStop->setText("启动服务器");
        logMessage("服务器已停止");
    }
}

void MainWindow::newConnection()
{
    QTcpSocket *clientSocket = server->nextPendingConnection();
    connect(clientSocket, &QTcpSocket::readyRead, this, &MainWindow::clientReadyRead);
    connect(clientSocket, &QTcpSocket::disconnected, this, &MainWindow::clientDisconnected);

    logMessage("新客户端连接，IP: " + clientSocket->peerAddress().toString());
}

void MainWindow::clientReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    QByteArray data = socket->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        qDebug() << "无效的JSON数据";
        return;
    }

    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "login") {
        QString username = obj["username"].toString();
        if (username.isEmpty()) {
            sendToClient(socket, QJsonObject{{"type", "error"}, {"message", "用户名不能为空"}});
            socket->disconnectFromHost();
            return;
        }

        // 检查用户名是否已存在
        if (clients.values().contains(username)) {
            sendToClient(socket, QJsonObject{{"type", "error"}, {"message", "用户名已存在"}});
            socket->disconnectFromHost();
            return;
        }

        clients[socket] = username;
        logMessage("用户 [" + username + "] 进入聊天室");

        // 发送登录成功消息
        sendToClient(socket, QJsonObject{{"type", "login_success"}});

        // 立即给新用户发送当前用户列表
        QJsonObject userListObj;
        userListObj["type"] = "userlist";
        QJsonArray userArray;
        for (const QString &name : clients.values()) {
            userArray.append(name);
        }
        userListObj["users"] = userArray;
        sendToClient(socket, userListObj);

        // 然后广播给所有用户
        broadcastUserList();

    } else if (type == "message") {
        QString username = clients.value(socket);
        if (username.isEmpty()) return;

        QString message = obj["message"].toString();
        if (message.isEmpty()) return;

        logMessage("[" + username + "] 说: " + message);
        broadcastMessage(username, message);

    } else if (type == "logout") {
        QString username = clients.value(socket);
        if (!username.isEmpty()) {
            logMessage("用户 [" + username + "] 离开聊天室");
            clients.remove(socket);
            broadcastUserList();
        }
        socket->disconnectFromHost();
    }
}
void MainWindow::clientDisconnected()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) return;

    QString username = clients.value(socket);
    if (!username.isEmpty()) {
        logMessage("用户 [" + username + "] 断开连接");
        clients.remove(socket);
        broadcastUserList();
    }
    socket->deleteLater();
}

void MainWindow::broadcastUserList()
{
    QJsonObject obj;
    obj["type"] = "userlist";

    QJsonArray userArray;
    for (const QString &username : clients.values()) {
        userArray.append(username);
    }
    obj["users"] = userArray;

    QJsonDocument doc(obj);
    QByteArray data = doc.toJson();

    // 发送给所有客户端
    for (QTcpSocket *socket : clients.keys()) {
        if (socket->state() == QTcpSocket::ConnectedState) {
            socket->write(data);
        }
    }

    logMessage("当前在线: " + QString::number(clients.size()) + "人");
}

void MainWindow::broadcastMessage(QString sender, QString message)
{
    QJsonObject obj;
    obj["type"] = "message";
    obj["sender"] = sender;
    obj["message"] = message;

    QJsonDocument doc(obj);
    QByteArray data = doc.toJson();

    // 发送给所有客户端
    for (QTcpSocket *socket : clients.keys()) {
        if (socket->state() == QTcpSocket::ConnectedState) {
            socket->write(data);
        }
    }
}

void MainWindow::sendToClient(QTcpSocket *socket, const QJsonObject &obj)
{
    QJsonDocument doc(obj);
    socket->write(doc.toJson());
}

void MainWindow::logMessage(QString msg)
{
    QString timestamp = QDateTime::currentDateTime().toString("[hh:mm:ss] ");
    ui->plainTextEdit->appendPlainText(timestamp + msg);
}
