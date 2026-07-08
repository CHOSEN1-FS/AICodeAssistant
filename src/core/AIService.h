#ifndef AISERVICE_H
#define AISERVICE_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonArray>
#include <QJsonObject>
#include "Message.h"
#include "SSEClient.h"

class AIService : public QObject {
    Q_OBJECT
public:
    explicit AIService(QObject* parent = nullptr);

    void setApiKey(const QString& apiKey);
    void setModel(const QString& model);
    QString apiKey() const { return m_apiKey; }
    QString model() const { return m_model; }

    // 发送消息（触发 AI 流式回复）
    // 额外 context 可选——由 RAGService 提供检索结果注入
    void sendMessage(const QList<Message>& conversation, const QString& ragContext = QString());

    void cancelRequest();
    bool isBusy() const { return m_busy; }

signals:
    void textReceived(const QString& text);
    void responseFinished();
    void errorOccurred(const QString& errorMessage);

private slots:
    void onReadyRead();
    void onReplyFinished();
    void onSseTextReceived(const QString& text);
    void onSseErrorReceived(const QString& error);
    void onSseStreamFinished();

private:
    QJsonObject buildRequestBody(const QList<Message>& conversation, const QString& ragContext);
    QJsonObject buildToolCallRequestBody(const QList<Message>& conversation, const QString& ragContext);

    QNetworkAccessManager* m_networkManager;
    SSEClient* m_sseClient;
    QNetworkReply* m_currentReply = nullptr;

    QString m_apiKey;
    QString m_model = "deepseek-chat";
    bool m_busy = false;

    static const QString API_BASE_URL;
};

#endif
