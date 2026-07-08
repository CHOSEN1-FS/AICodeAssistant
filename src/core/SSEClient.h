#ifndef SSECLIENT_H
#define SSECLIENT_H

#include <QObject>
#include <QByteArray>
#include <QString>

/**
 * SSEClient - 解析 Server-Sent Events 流式数据
 *
 * SSE 格式示例：
 *   data: {"choices":[{"delta":{"content":"Hello"},"index":0}]}
 *   data: [DONE]
 *
 * Qt 的 QNetworkReply::readyRead 可能返回不完整的行，
 * 此缓冲区负责拼合和按行解析。
 */
class SSEClient : public QObject {
    Q_OBJECT
public:
    explicit SSEClient(QObject* parent = nullptr);

    // 向缓冲区追加新收到的数据，并尝试解析完整的 SSE 事件
    void feed(const QByteArray& chunk);

    // 重置缓冲区（新请求开始时调用）
    void reset();

signals:
    // 解析出一段文本内容
    void textReceived(const QString& text);

    // 遇到错误
    void errorReceived(const QString& error);

    // SSE 流结束（收到 [DONE]）
    void streamFinished();

private:
    void processLine(const QString& line);

    QByteArray m_buffer;   // 缓冲未完成的数据
};

#endif // SSECLIENT_H
