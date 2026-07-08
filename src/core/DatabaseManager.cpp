#include "DatabaseManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

DatabaseManager::DatabaseManager(QObject* parent)
    : QObject(parent)
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_db.isOpen())
        m_db.close();
}

bool DatabaseManager::initialize(const QString& dbPath)
{
    QString path = dbPath;
    if (path.isEmpty()) {
        QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir dir(dataDir);
        if (!dir.exists())
            dir.mkpath(".");
        path = dir.filePath("ai_assistant.db");
    }

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qWarning() << "Failed to open database:" << m_db.lastError().text();
        return false;
    }

    // 启用 WAL 模式提升并发性能
    QSqlQuery query(m_db);
    query.exec("PRAGMA journal_mode=WAL");
    query.exec("PRAGMA foreign_keys=ON");

    return createTables();
}

bool DatabaseManager::createTables()
{
    QSqlQuery query(m_db);

    // 会话表
    bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS sessions ("
        "  id TEXT PRIMARY KEY,"
        "  title TEXT,"
        "  created_at TEXT,"
        "  updated_at TEXT"
        ")"
    );
    if (!ok) {
        qWarning() << "Failed to create sessions table:" << query.lastError().text();
        return false;
    }

    // 消息表
    ok = query.exec(
        "CREATE TABLE IF NOT EXISTS messages ("
        "  id TEXT PRIMARY KEY,"
        "  session_id TEXT,"
        "  role INTEGER,"
        "  content TEXT,"
        "  timestamp TEXT,"
        "  FOREIGN KEY (session_id) REFERENCES sessions(id) ON DELETE CASCADE"
        ")"
    );
    if (!ok) {
        qWarning() << "Failed to create messages table:" << query.lastError().text();
        return false;
    }

    // 配置表
    ok = query.exec(
        "CREATE TABLE IF NOT EXISTS settings ("
        "  key TEXT PRIMARY KEY,"
        "  value TEXT"
        ")"
    );
    if (!ok) {
        qWarning() << "Failed to create settings table:" << query.lastError().text();
        return false;
    }

    return true;
}

// ======== 会话操作 ========

bool DatabaseManager::saveSession(const ChatSession& session)
{
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT OR REPLACE INTO sessions (id, title, created_at, updated_at) "
        "VALUES (:id, :title, :created, :updated)"
    );
    query.bindValue(":id", session.id());
    query.bindValue(":title", session.title());
    query.bindValue(":created", session.createdAt().toString(Qt::ISODate));
    query.bindValue(":updated", session.updatedAt().toString(Qt::ISODate));

    if (!query.exec()) {
        qWarning() << "Failed to save session:" << query.lastError().text();
        return false;
    }

    // 同时保存会话中的消息
    for (const auto& msg : session.messages()) {
        saveMessage(msg);
    }

    return true;
}

bool DatabaseManager::deleteSession(const QString& sessionId)
{
    QSqlQuery query(m_db);

    // 先删消息（外键级联应该也会处理，但显式删除更可靠）
    query.prepare("DELETE FROM messages WHERE session_id = :id");
    query.bindValue(":id", sessionId);
    query.exec();

    // 再删会话
    query.prepare("DELETE FROM sessions WHERE id = :id");
    query.bindValue(":id", sessionId);

    if (!query.exec()) {
        qWarning() << "Failed to delete session:" << query.lastError().text();
        return false;
    }
    return true;
}

ChatSession DatabaseManager::loadSession(const QString& sessionId)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT id, title, created_at, updated_at FROM sessions WHERE id = :id");
    query.bindValue(":id", sessionId);

    ChatSession session;
    if (query.exec() && query.next()) {
        QJsonObject obj;
        obj["id"] = query.value(0).toString();
        obj["title"] = query.value(1).toString();
        obj["createdAt"] = query.value(2).toString();
        obj["updatedAt"] = query.value(3).toString();

        // 加载消息
        QJsonArray msgs;
        auto messages = loadMessages(sessionId);
        for (const auto& msg : messages) {
            msgs.append(msg.toJson());
        }
        obj["messages"] = msgs;

        session = ChatSession::fromJson(obj);
    }

    return session;
}

QList<ChatSession> DatabaseManager::loadAllSessions()
{
    QList<ChatSession> sessions;
    QSqlQuery query(m_db);

    if (query.exec("SELECT id FROM sessions ORDER BY updated_at DESC")) {
        while (query.next()) {
            ChatSession session = loadSession(query.value(0).toString());
            sessions.append(session);
        }
    }

    return sessions;
}

// ======== 消息操作 ========

bool DatabaseManager::saveMessage(const Message& msg)
{
    QSqlQuery query(m_db);
    query.prepare(
        "INSERT OR REPLACE INTO messages (id, session_id, role, content, timestamp) "
        "VALUES (:id, :sid, :role, :content, :ts)"
    );
    query.bindValue(":id", msg.id);
    query.bindValue(":sid", msg.sessionId);
    query.bindValue(":role", static_cast<int>(msg.role));
    query.bindValue(":content", msg.content);
    query.bindValue(":ts", msg.timestamp.toString(Qt::ISODate));

    if (!query.exec()) {
        qWarning() << "Failed to save message:" << query.lastError().text();
        return false;
    }
    return true;
}

QList<Message> DatabaseManager::loadMessages(const QString& sessionId)
{
    QList<Message> messages;
    QSqlQuery query(m_db);
    query.prepare(
        "SELECT id, session_id, role, content, timestamp FROM messages "
        "WHERE session_id = :sid ORDER BY timestamp ASC"
    );
    query.bindValue(":sid", sessionId);

    if (query.exec()) {
        while (query.next()) {
            QJsonObject obj;
            obj["id"] = query.value(0).toString();
            obj["sessionId"] = query.value(1).toString();
            obj["role"] = query.value(2).toInt();
            obj["content"] = query.value(3).toString();
            obj["timestamp"] = query.value(4).toString();
            messages.append(Message::fromJson(obj));
        }
    }

    return messages;
}

bool DatabaseManager::deleteMessages(const QString& sessionId)
{
    QSqlQuery query(m_db);
    query.prepare("DELETE FROM messages WHERE session_id = :sid");
    query.bindValue(":sid", sessionId);

    if (!query.exec()) {
        qWarning() << "Failed to delete messages:" << query.lastError().text();
        return false;
    }
    return true;
}

// ======== 配置操作 ========

void DatabaseManager::saveSetting(const QString& key, const QString& value)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT OR REPLACE INTO settings (key, value) VALUES (:k, :v)");
    query.bindValue(":k", key);
    query.bindValue(":v", value);
    if (!query.exec()) {
        qWarning() << "Failed to save setting:" << query.lastError().text();
    }
}

QString DatabaseManager::loadSetting(const QString& key, const QString& defaultValue)
{
    QSqlQuery query(m_db);
    query.prepare("SELECT value FROM settings WHERE key = :k");
    query.bindValue(":k", key);

    if (query.exec() && query.next()) {
        return query.value(0).toString();
    }
    return defaultValue;
}
