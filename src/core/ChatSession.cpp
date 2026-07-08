#include "ChatSession.h"

ChatSession::ChatSession()
    : m_id(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_createdAt(QDateTime::currentDateTime())
    , m_updatedAt(QDateTime::currentDateTime())
{
}

ChatSession::ChatSession(const QString& title)
    : m_id(QUuid::createUuid().toString(QUuid::WithoutBraces))
    , m_title(title)
    , m_createdAt(QDateTime::currentDateTime())
    , m_updatedAt(QDateTime::currentDateTime())
{
}

void ChatSession::setTitle(const QString& title)
{
    m_title = title;
    m_updatedAt = QDateTime::currentDateTime();
}

void ChatSession::setMessages(const QList<Message>& messages)
{
    m_messages = messages;
    m_updatedAt = QDateTime::currentDateTime();
}

void ChatSession::addMessage(const Message& msg)
{
    m_messages.append(msg);
    m_updatedAt = QDateTime::currentDateTime();

    // 如果还没有标题，用第一条用户消息自动生成
    if (m_title.isEmpty() && msg.role == Message::User) {
        m_title = msg.content.left(30).trimmed();
        if (msg.content.length() > 30)
            m_title += "...";
    }
}

void ChatSession::removeMessage(const QString& messageId)
{
    for (int i = 0; i < m_messages.size(); ++i) {
        if (m_messages[i].id == messageId) {
            m_messages.removeAt(i);
            m_updatedAt = QDateTime::currentDateTime();
            return;
        }
    }
}

void ChatSession::clearMessages()
{
    m_messages.clear();
    m_updatedAt = QDateTime::currentDateTime();
}

Message& ChatSession::lastMessage()
{
    return m_messages.last();
}

QString ChatSession::previewText(int maxLength) const
{
    if (m_messages.isEmpty())
        return QStringLiteral("空对话");

    // 找到最后一条用户或 AI 消息
    for (int i = m_messages.size() - 1; i >= 0; --i) {
        if (m_messages[i].role != Message::System) {
            QString text = m_messages[i].content;
            // 去掉换行和多余空格
            text = text.simplified();
            if (text.length() > maxLength)
                return text.left(maxLength) + "...";
            return text;
        }
    }
    return QStringLiteral("空对话");
}

QJsonObject ChatSession::toJson() const
{
    QJsonObject obj;
    obj["id"] = m_id;
    obj["title"] = m_title;
    obj["createdAt"] = m_createdAt.toString(Qt::ISODate);
    obj["updatedAt"] = m_updatedAt.toString(Qt::ISODate);

    QJsonArray msgs;
    for (const auto& msg : m_messages) {
        msgs.append(msg.toJson());
    }
    obj["messages"] = msgs;
    return obj;
}

ChatSession ChatSession::fromJson(const QJsonObject& obj)
{
    ChatSession session;
    session.m_id = obj["id"].toString();
    session.m_title = obj["title"].toString();
    session.m_createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    session.m_updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);

    const QJsonArray msgs = obj["messages"].toArray();
    for (const auto& msgVal : msgs) {
        session.m_messages.append(Message::fromJson(msgVal.toObject()));
    }
    return session;
}
