#ifndef MCPCLIENT_H
#define MCPCLIENT_H

#include <QObject>
#include <QProcess>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>

struct MCPTool {
    QString name;
    QString description;
    QJsonObject inputSchema;
};

class MCPClient : public QObject {
    Q_OBJECT
public:
    explicit MCPClient(QObject* parent = nullptr);
    ~MCPClient();

    // 服务器连接
    void startServer(const QString& command, const QStringList& args);
    void stopServer();
    bool isRunning() const { return m_process && m_process->state() == QProcess::Running; }
    bool isInitialized() const { return m_initialized; }

    // MCP 协议方法
    void initialize();
    void listTools();
    void callTool(const QString& name, const QJsonObject& args);
    void ping();

    // 服务器信息
    QString serverName() const { return m_serverName; }
    void setServerName(const QString& name) { m_serverName = name; }
    QList<MCPTool> tools() const { return m_tools; }

signals:
    void initialized(const QString& serverInfo);
    void toolsReceived(const QList<MCPTool>& tools);
    void toolResult(const QString& toolName, const QJsonObject& result);
    void toolError(const QString& toolName, const QString& error);
    void pong();
    void disconnected();
    void errorOccurred(const QString& error);

private slots:
    void onReadyRead();
    void onProcessFinished();
    void onProcessError();

private:
    int sendRequest(const QString& method, const QJsonObject& params = {});
    void handleResponse(const QJsonObject& msg);

    QProcess* m_process = nullptr;
    QString m_serverName;
    bool m_initialized = false;
    int m_requestId = 0;
    QList<MCPTool> m_tools;
    QByteArray m_buffer;
    QTimer* m_keepAliveTimer = nullptr;
};

#endif
