#ifndef MCPSERVERMANAGER_H
#define MCPSERVERMANAGER_H

#include <QObject>
#include <QList>
#include <QMap>
#include "MCPClient.h"

struct MCPServerConfig {
    QString name;
    QString command;
    QStringList args;
    bool autoStart = false;
};

class MCPServerManager : public QObject {
    Q_OBJECT
public:
    explicit MCPServerManager(QObject* parent = nullptr);

    // 配置管理
    void addServer(const MCPServerConfig& config);
    void removeServer(const QString& name);
    QList<MCPServerConfig> allConfigs() const { return m_configs; }
    void setConfigs(const QList<MCPServerConfig>& configs) { m_configs = configs; }

    // 运行控制
    void startServer(const QString& name);
    void stopServer(const QString& name);
    void stopAll();
    void startAutoStartServers();

    // 状态查询
    MCPClient* client(const QString& name) const;
    bool isRunning(const QString& name) const;
    bool isInitialized(const QString& name) const;
    bool hasClient(const QString& name) const { return m_clients.contains(name); }
    QStringList runningServers() const { return m_clients.keys(); }
    QStringList initializedServers() const;

    // 序列化
    QJsonArray configsToJson() const;
    void configsFromJson(const QJsonArray& arr);

signals:
    void serverInitialized(const QString& name);
    void serverDisconnected(const QString& name);
    void serverError(const QString& name, const QString& error);
    void toolResult(const QString& serverName, const QString& toolName, const QJsonObject& result);

private:
    QList<MCPServerConfig> m_configs;
    QMap<QString, MCPClient*> m_clients;
};

#endif
