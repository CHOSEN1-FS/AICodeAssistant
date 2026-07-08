#include "MCPServerManager.h"
#include <QJsonArray>
#include <QJsonObject>

MCPServerManager::MCPServerManager(QObject* parent)
    : QObject(parent)
{
}

void MCPServerManager::addServer(const MCPServerConfig& config)
{
    // 如果已存在同名的，先移除
    for (int i = 0; i < m_configs.size(); ++i) {
        if (m_configs[i].name == config.name) {
            stopServer(config.name);
            m_configs[i] = config;
            return;
        }
    }
    m_configs.append(config);
}

void MCPServerManager::removeServer(const QString& name)
{
    stopServer(name);
    m_configs.erase(std::remove_if(m_configs.begin(), m_configs.end(),
                                   [&](const MCPServerConfig& c) { return c.name == name; }),
                    m_configs.end());
}

void MCPServerManager::startServer(const QString& name)
{
    if (m_clients.contains(name)) {
        // 已启动
        return;
    }

    MCPServerConfig config;
    bool found = false;
    for (const auto& c : m_configs) {
        if (c.name == name) {
            config = c;
            found = true;
            break;
        }
    }
    if (!found) return;

    MCPClient* client = new MCPClient(this);
    client->setServerName(name);

    connect(client, &MCPClient::initialized, this, [this, name](const QString&) {
        emit serverInitialized(name);
    });

    connect(client, &MCPClient::disconnected, this, [this, name]() {
        m_clients.remove(name);
        emit serverDisconnected(name);
    });

    connect(client, &MCPClient::errorOccurred, this, [this, name](const QString& error) {
        emit serverError(name, error);
    });

    connect(client, &MCPClient::toolResult, this, [this, name](const QString& toolName, const QJsonObject& result) {
        emit toolResult(name, toolName, result);
    });

    m_clients[name] = client;
    client->startServer(config.command, config.args);
}

void MCPServerManager::stopServer(const QString& name)
{
    if (m_clients.contains(name)) {
        m_clients[name]->stopServer();
        m_clients[name]->deleteLater();
        m_clients.remove(name);
        emit serverDisconnected(name);
    }
}

void MCPServerManager::stopAll()
{
    QStringList names = m_clients.keys();
    for (const auto& name : names)
        stopServer(name);
}

void MCPServerManager::startAutoStartServers()
{
    for (const auto& config : m_configs) {
        if (config.autoStart)
            startServer(config.name);
    }
}

MCPClient* MCPServerManager::client(const QString& name) const
{
    return m_clients.value(name, nullptr);
}

bool MCPServerManager::isRunning(const QString& name) const
{
    return m_clients.contains(name) && m_clients[name]->isRunning();
}

bool MCPServerManager::isInitialized(const QString& name) const
{
    return m_clients.contains(name) && m_clients[name]->isInitialized();
}

QStringList MCPServerManager::initializedServers() const
{
    QStringList result;
    for (auto it = m_clients.begin(); it != m_clients.end(); ++it) {
        if (it.value()->isInitialized())
            result.append(it.key());
    }
    return result;
}

QJsonArray MCPServerManager::configsToJson() const
{
    QJsonArray arr;
    for (const auto& c : m_configs) {
        QJsonObject obj;
        obj["name"] = c.name;
        obj["command"] = c.command;
        QJsonArray args;
        for (const auto& a : c.args)
            args.append(a);
        obj["args"] = args;
        obj["autoStart"] = c.autoStart;
        arr.append(obj);
    }
    return arr;
}

void MCPServerManager::configsFromJson(const QJsonArray& arr)
{
    m_configs.clear();
    for (const auto& val : arr) {
        QJsonObject obj = val.toObject();
        MCPServerConfig config;
        config.name = obj["name"].toString();
        config.command = obj["command"].toString();
        for (const auto& a : obj["args"].toArray())
            config.args.append(a.toString());
        config.autoStart = obj["autoStart"].toBool();
        m_configs.append(config);
    }
}
