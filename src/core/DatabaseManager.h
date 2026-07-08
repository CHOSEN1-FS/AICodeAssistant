#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QList>
#include "ChatSession.h"
#include "Message.h"

class DatabaseManager : public QObject {
    Q_OBJECT
public:
    explicit DatabaseManager(QObject* parent = nullptr);
    ~DatabaseManager();

    bool initialize(const QString& dbPath = QString());

    // 会话操作
    bool saveSession(const ChatSession& session);
    bool deleteSession(const QString& sessionId);
    ChatSession loadSession(const QString& sessionId);
    QList<ChatSession> loadAllSessions();

    // 消息操作
    bool saveMessage(const Message& msg);
    QList<Message> loadMessages(const QString& sessionId);
    bool deleteMessages(const QString& sessionId);

    // 配置操作
    void saveSetting(const QString& key, const QString& value);
    QString loadSetting(const QString& key, const QString& defaultValue = QString());

private:
    bool createTables();
    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H
