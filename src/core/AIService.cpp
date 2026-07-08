#include "AIService.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QDebug>

const QString AIService::API_BASE_URL = "https://api.deepseek.com";

AIService::AIService(QObject* parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_sseClient(new SSEClient(this))
{
    connect(m_sseClient, &SSEClient::textReceived,
            this, &AIService::onSseTextReceived);
    connect(m_sseClient, &SSEClient::errorReceived,
            this, &AIService::onSseErrorReceived);
    connect(m_sseClient, &SSEClient::streamFinished,
            this, &AIService::onSseStreamFinished);
}

void AIService::setApiKey(const QString& apiKey)
{
    m_apiKey = apiKey;
}

void AIService::setModel(const QString& model)
{
    m_model = model;
}

void AIService::sendMessage(const QList<Message>& conversation, const QString& ragContext)
{
    if (m_busy) {
        emit errorOccurred("已有请求正在进行中");
        return;
    }
    if (m_apiKey.isEmpty()) {
        emit errorOccurred("请先在设置中输入 API Key");
        return;
    }

    m_sseClient->reset();
    m_busy = true;

    // 构建请求体（包含可选的 RAG 上下文）
    QJsonObject body = buildRequestBody(conversation, ragContext);
    QByteArray postData = QJsonDocument(body).toJson(QJsonDocument::Compact);

    QUrl url(API_BASE_URL + "/chat/completions");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + m_apiKey).toUtf8());
    request.setRawHeader("Accept", "text/event-stream");

    m_currentReply = m_networkManager->post(request, postData);

    connect(m_currentReply, &QNetworkReply::readyRead,
            this, &AIService::onReadyRead);
    connect(m_currentReply, &QNetworkReply::finished,
            this, &AIService::onReplyFinished);
}

void AIService::cancelRequest()
{
    if (m_currentReply) {
        m_currentReply->abort();
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
    }
    m_busy = false;
    m_sseClient->reset();
}

QJsonObject AIService::buildRequestBody(const QList<Message>& conversation, const QString& ragContext)
{
    QJsonObject body;
    body["model"] = m_model;
    body["stream"] = true;

    QJsonArray messages;

    // 系统提示词
    QJsonObject systemMsg;
    systemMsg["role"] = "system";
    systemMsg["content"] =
        "你是一位资深的软件开发工程师，精通多种编程语言和框架。"
        "你的任务是帮助用户编写、解释、调试和优化代码。"
        "回答时请提供详细、准确的技术信息，并在适当时附上代码示例。"
        "对于代码块，请使用 ```language 格式标注。";

    // 如果有 RAG 上下文，注入到系统提示中
    if (!ragContext.isEmpty()) {
        systemMsg["content"] = QString(
            "你是一位资深的软件开发工程师。"
            "如果下面找到的代码片段与用户问题相关，请基于这些代码回答，并引用具体文件和行号。\n"
            "如果代码片段与问题无关，请像平时一样正常回答，不受限于这些代码。\n\n"
            "相关代码片段：\n%1")
            .arg(ragContext);
    }

    messages.append(systemMsg);

    // 对话历史
    for (const auto& msg : conversation)
        messages.append(msg.toApiMessage());

    body["messages"] = messages;
    body["temperature"] = 0.7;
    body["max_tokens"] = 4096;

    return body;
}

void AIService::onReadyRead()
{
    if (!m_currentReply) return;
    QByteArray data = m_currentReply->readAll();
    m_sseClient->feed(data);
}

void AIService::onReplyFinished()
{
    if (!m_currentReply) return;

    int statusCode = m_currentReply->attribute(
        QNetworkRequest::HttpStatusCodeAttribute).toInt();

    if (m_currentReply->error() != QNetworkReply::NoError) {
        if (m_currentReply->error() == QNetworkReply::OperationCanceledError) {
            m_currentReply->deleteLater();
            m_currentReply = nullptr;
            m_busy = false;
            return;
        }

        QString errorMsg;
        if (statusCode == 401)
            errorMsg = "API Key 无效，请检查设置";
        else if (statusCode == 429)
            errorMsg = "请求过于频繁，请稍后再试";
        else if (statusCode == 500)
            errorMsg = "DeepSeek 服务端错误，请稍后再试";
        else
            errorMsg = "网络错误: " + m_currentReply->errorString();
        emit errorOccurred(errorMsg);
    }

    m_currentReply->deleteLater();
    m_currentReply = nullptr;
    m_busy = false;
    emit responseFinished();
}

void AIService::onSseTextReceived(const QString& text)
{
    emit textReceived(text);
}

void AIService::onSseErrorReceived(const QString& error)
{
    m_busy = false;
    emit errorOccurred(error);
}

void AIService::onSseStreamFinished()
{
    m_busy = false;
    emit responseFinished();
}
