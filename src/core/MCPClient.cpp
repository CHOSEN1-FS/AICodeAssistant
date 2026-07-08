#include "MCPClient.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

MCPClient::MCPClient(QObject* parent)
    : QObject(parent)
    , m_keepAliveTimer(new QTimer(this))
{
    m_keepAliveTimer->setInterval(30000);  // 30s ping
    connect(m_keepAliveTimer, &QTimer::timeout, this, &MCPClient::ping);
}

MCPClient::~MCPClient()
{
    stopServer();
}

void MCPClient::startServer(const QString& command, const QStringList& args)
{
    if (m_process) stopServer();

    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);

    connect(m_process, &QProcess::readyReadStandardOutput, this, &MCPClient::onReadyRead);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &MCPClient::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred, this, &MCPClient::onProcessError);

    m_initialized = false;
    m_tools.clear();
    m_buffer.clear();

    m_process->start(command, args);

    if (!m_process->waitForStarted(5000)) {
        emit errorOccurred("无法启动 MCP 服务器: " + command);
        return;
    }

    // 启动后自动握手
    QTimer::singleShot(500, this, &MCPClient::initialize);
}

void MCPClient::stopServer()
{
    m_keepAliveTimer->stop();
    if (m_process) {
        m_process->kill();
        m_process->waitForFinished(3000);
        m_process->deleteLater();
        m_process = nullptr;
    }
    m_initialized = false;
    m_tools.clear();
}

void MCPClient::initialize()
{
    QJsonObject params;
    params["protocolVersion"] = "2025-03-26";
    QJsonObject capabilities;
    capabilities["experimental"] = QJsonObject();
    params["capabilities"] = capabilities;
    QJsonObject clientInfo;
    clientInfo["name"] = "AI-Code-Assistant";
    clientInfo["version"] = "1.0.0";
    params["clientInfo"] = clientInfo;
    sendRequest("initialize", params);
}

void MCPClient::listTools()
{
    sendRequest("tools/list");
}

void MCPClient::callTool(const QString& name, const QJsonObject& args)
{
    QJsonObject params;
    params["name"] = name;
    params["arguments"] = args;
    sendRequest("tools/call", params);
}

void MCPClient::ping()
{
    if (m_process && m_process->state() == QProcess::Running)
        sendRequest("ping");
}

int MCPClient::sendRequest(const QString& method, const QJsonObject& params)
{
    int id = ++m_requestId;
    QJsonObject msg;
    msg["jsonrpc"] = "2.0";
    msg["id"] = id;
    msg["method"] = method;
    if (!params.isEmpty())
        msg["params"] = params;

    QByteArray data = QJsonDocument(msg).toJson(QJsonDocument::Compact) + "\n";
    if (m_process && m_process->state() == QProcess::Running) {
        m_process->write(data);
    }
    return id;
}

void MCPClient::onReadyRead()
{
    if (!m_process) return;

    m_buffer.append(m_process->readAllStandardOutput());

    // 按行解析 JSON-RPC 响应
    while (true) {
        int pos = m_buffer.indexOf('\n');
        if (pos == -1) break;

        QByteArray line = m_buffer.left(pos).trimmed();
        m_buffer.remove(0, pos + 1);

        if (line.isEmpty()) continue;

        QJsonDocument doc = QJsonDocument::fromJson(line);
        if (doc.isNull() || !doc.isObject()) continue;

        handleResponse(doc.object());
    }
}

void MCPClient::handleResponse(const QJsonObject& msg)
{
    // 检查是否是通知（没有 id）
    if (msg.contains("method")) {
        // 服务器主动发来的通知
        return;
    }

    // 检查是否有 error
    if (msg.contains("error") && !msg["error"].isNull()) {
        QJsonObject err = msg["error"].toObject();
        emit errorOccurred("MCP 错误: " + err["message"].toString());
        return;
    }

    QJsonObject result = msg["result"].toObject();
    Q_UNUSED(result)

    // 根据响应的 id 判断是哪个请求的回复
    // 简化：直接检查 result 内容
    if (result.contains("protocolVersion")) {
        // initialize 响应
        m_initialized = true;
        emit initialized(result["serverInfo"].toObject()["name"].toString());
        m_keepAliveTimer->start();
        // 握手成功后获取工具列表
        listTools();
    } else if (result.contains("tools")) {
        // tools/list 响应
        m_tools.clear();
        QJsonArray tools = result["tools"].toArray();
        for (const auto& t : tools) {
            QJsonObject to = t.toObject();
            MCPTool tool;
            tool.name = to["name"].toString();
            tool.description = to["description"].toString();
            tool.inputSchema = to["inputSchema"].toObject();
            m_tools.append(tool);
        }
        emit toolsReceived(m_tools);
    } else if (result.contains("content")) {
        // tools/call 响应
        QString toolName;
        // 从调用的上下文推断工具名
        emit toolResult(toolName, result);
    } else if (msg["id"].toInt() > 0) {
        // ping 响应或其他
        emit pong();
    }
}

void MCPClient::onProcessFinished()
{
    m_initialized = false;
    m_keepAliveTimer->stop();
    emit disconnected();
}

void MCPClient::onProcessError()
{
    if (m_process) {
        emit errorOccurred("MCP 进程错误: " + m_process->errorString());
    }
}
