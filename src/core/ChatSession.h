#ifndef CHATSESSION_H
#define CHATSESSION_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonArray>
#include <QList>
#include <QUuid>
#include "Message.h"

class ChatSession {
public:
    ChatSession();
    explicit ChatSession(const QString& title);

    // GET
    QString id() const { return m_id; }
    QString title() const { return m_title; }
    QDateTime createdAt() const { return m_createdAt; }
    QDateTime updatedAt() const { return m_updatedAt; }
    const QList<Message>& messages() const { return m_messages; }
    int messageCount() const { return m_messages.size(); }

    // SET
    void setTitle(const QString& title);
    void setMessages(const QList<Message>& messages);

    // 消息操作
    void addMessage(const Message& msg);
    void removeMessage(const QString& messageId);
    void clearMessages();
    Message& lastMessage();
    bool isEmpty() const { return m_messages.isEmpty(); }

    // 从最后一条消息的预览摘要（侧边栏显示用）
    QString previewText(int maxLength = 50) const;

    // 序列化
    QJsonObject toJson() const;
    static ChatSession fromJson(const QJsonObject& obj);

private:
    QString   m_id;
    QString   m_title;
    QDateTime m_createdAt;
    QDateTime m_updatedAt;
    QList<Message> m_messages;
};

#endif // CHATSESSION_H
