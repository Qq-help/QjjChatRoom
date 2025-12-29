#ifndef MESSAGE_H
#define MESSAGE_H

#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>

enum MessageType {
    MSG_NORMAL,      // 普通消息
    MSG_LOGIN,       // 登录
    MSG_LOGOUT,      // 退出
    MSG_USERLIST     // 用户列表更新
};

struct ChatMessage {
    MessageType type;
    QString sender;
    QString content;
    QString receiver;  // 为空表示广播
    QDateTime timestamp;

    QJsonObject toJson() const {
        QJsonObject json;
        json["type"] = static_cast<int>(type);  // 修正：添加 static_cast<int>
        json["sender"] = sender;
        json["content"] = content;
        json["receiver"] = receiver;
        json["timestamp"] = timestamp.toString(Qt::ISODate);
        return json;
    }

    static ChatMessage fromJson(const QJsonObject &json) {
        ChatMessage msg;
        msg.type = static_cast<MessageType>(json["type"].toInt());
        msg.sender = json["sender"].toString();
        msg.content = json["content"].toString();
        msg.receiver = json["receiver"].toString();
        msg.timestamp = QDateTime::fromString(json["timestamp"].toString(), Qt::ISODate);
        return msg;
    }

    QByteArray toByteArray() const {
        QJsonDocument doc(toJson());
        return doc.toJson();
    }

    static ChatMessage fromByteArray(const QByteArray &data) {
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (doc.isNull() || !doc.isObject()) {
            // 返回一个空的 ChatMessage
            return ChatMessage();
        }
        return fromJson(doc.object());
    }
};

#endif // MESSAGE_H
