#ifndef MESSAGE_H
#define MESSAGE_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>

struct Message {
    enum Role {
        User = 0,
        Assistant,
        System
    };

    QString     id;
    QString     sessionId;
    Role        role = User;
    QString     content;
    QDateTime   timestamp;
    bool        isStreaming = false;  // 标记是否正在流式输出中

    Message() = default;

    Message(const QString& sessionId, Role role, const QString& content)
        : id(QUuid::createUuid().toString(QUuid::WithoutBraces))
        , sessionId(sessionId)
        , role(role)
        , content(content)
        , timestamp(QDateTime::currentDateTime())
    {
    }

    // 序列化到 JSON（存数据库用）
    QJsonObject toJson() const {
        QJsonObject obj;
        obj["id"] = id;
        obj["sessionId"] = sessionId;
        obj["role"] = static_cast<int>(role);
        obj["content"] = content;
        obj["timestamp"] = timestamp.toString(Qt::ISODate);
        return obj;
    }

    // 从 JSON 反序列化
    static Message fromJson(const QJsonObject& obj) {
        Message msg;
        msg.id = obj["id"].toString();
        msg.sessionId = obj["sessionId"].toString();
        msg.role = static_cast<Role>(obj["role"].toInt());
        msg.content = obj["content"].toString();
        msg.timestamp = QDateTime::fromString(obj["timestamp"].toString(), Qt::ISODate);
        return msg;
    }

    // 转 DeepSeek API 消息格式
    QJsonObject toApiMessage() const {
        QJsonObject obj;
        switch (role) {
        case User:      obj["role"] = "user";      break;
        case Assistant: obj["role"] = "assistant";  break;
        case System:    obj["role"] = "system";     break;
        }
        obj["content"] = content;
        return obj;
    }

    // 角色名（UI 显示用）
    QString roleName() const {
        switch (role) {
        case User:      return "You";
        case Assistant: return "AI";
        case System:    return "System";
        }
        return "Unknown";
    }
};

#endif // MESSAGE_H
