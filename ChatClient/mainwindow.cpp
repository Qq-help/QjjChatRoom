#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , socket(new QTcpSocket(this))
{
    ui->setupUi(this);

    // 手动连接信号
    connect(ui->btLogin, &QPushButton::clicked, this, &MainWindow::on_btLogin_clicked);
    connect(ui->btSave, &QPushButton::clicked, this, &MainWindow::on_btSave_clicked);
    connect(ui->btLogout, &QPushButton::clicked, this, &MainWindow::on_btLogout_clicked);

    connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onSocketReadyRead);
    connect(socket, &QTcpSocket::connected, this, &MainWindow::onSocketConnected);
    connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onSocketDisconnected);

    connect(ui->leInput, &QLineEdit::returnPressed, this, &MainWindow::on_btSave_clicked);

    ui->stackedWidget->setCurrentWidget(ui->loginPage);
    ui->leServer->setText("127.0.0.1");
}

MainWindow::~MainWindow()
{
    if (socket->state() == QTcpSocket::ConnectedState) {
        on_btLogout_clicked();
    }
    delete ui;
}

void MainWindow::on_btLogin_clicked()
{
    QString serverAddr = ui->leServer->text();
    userName = ui->leUserName->text();

    if (serverAddr.isEmpty() || userName.isEmpty()) {
        QMessageBox::warning(this, "警告", "服务器地址和昵称不能为空");
        return;
    }

    if (socket->state() != QTcpSocket::UnconnectedState) {
        socket->disconnectFromHost();
        socket->waitForDisconnected(1000);
    }

    socket->connectToHost(serverAddr, 12345);
}

void MainWindow::onSocketConnected()
{
    // 发送登录信息
    QJsonObject obj;
    obj["type"] = "login";
    obj["username"] = userName;
    QJsonDocument doc(obj);
    socket->write(doc.toJson());
    socket->flush();

    // 切换到聊天页面（等待服务器确认登录成功）
    ui->stackedWidget->setCurrentWidget(ui->chatPage);
    ui->leInput->setFocus();
}

void MainWindow::onSocketDisconnected()
{
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
    ui->listWidget->clear();
    ui->textEdit->clear();
}

void MainWindow::onSocketReadyRead()
{
    QByteArray data = socket->readAll();
    qDebug() << "收到:" << data;

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) return;

    QJsonObject obj = doc.object();
    QString type = obj["type"].toString();

    if (type == "login_success") {
        // 登录成功，显示欢迎消息
        QString timestamp = QDateTime::currentDateTime().toString("[hh:mm:ss] ");
        ui->textEdit->append(timestamp + "欢迎进入聊天室！");

    } else if (type == "error") {
        QString error = obj["message"].toString();
        QMessageBox::warning(this, "错误", error);
        socket->disconnectFromHost();

    } else if (type == "message") {
        QString sender = obj["sender"].toString();
        QString msg = obj["message"].toString();

        QString timestamp = QDateTime::currentDateTime().toString("[hh:mm:ss] ");
        if (sender == userName) {
            ui->textEdit->append(timestamp + "我: " + msg);
        } else {
            ui->textEdit->append(timestamp + sender + ": " + msg);
        }

    } else if (type == "userlist") {
        ui->listWidget->clear();
        QJsonArray users = obj["users"].toArray();

        for (const QJsonValue &userValue : users) {
            QString user = userValue.toString();
            if (!user.isEmpty()) {
                ui->listWidget->addItem(user);
            }
        }
    }
}

void MainWindow::on_btSave_clicked()
{
    QString msg = ui->leInput->text().trimmed();
    if (msg.isEmpty() || socket->state() != QTcpSocket::ConnectedState) {
        return;
    }

    // 发送消息
    QJsonObject obj;
    obj["type"] = "message";
    obj["message"] = msg;
    QJsonDocument doc(obj);
    socket->write(doc.toJson());

    ui->leInput->clear();
    ui->leInput->setFocus();
}

void MainWindow::on_btLogout_clicked()
{
    if (socket->state() == QTcpSocket::ConnectedState) {
        // 发送退出消息
        QJsonObject obj;
        obj["type"] = "logout";
        QJsonDocument doc(obj);
        socket->write(doc.toJson());
        socket->flush();

        // 等待消息发送
        socket->waitForBytesWritten(1000);
    }

    socket->disconnectFromHost();

    // 重置界面
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
    ui->listWidget->clear();
    ui->textEdit->clear();
}
