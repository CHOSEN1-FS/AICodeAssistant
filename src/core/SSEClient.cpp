#include "SSEClient.h"
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

SSEClient::SSEClient(QObject* parent)
    : QObject(parent)
{
}

void SSEClient::reset()
{
    m_buffer.clear();
}

void SSEClient::feed(const QByteArray& chunk)
{
    m_buffer.append(chunk);

    // 按行分割处理（SSE 事件以 \n 分隔）
    while (true) {
        int pos = m_buffer.indexOf('\n');
        if (pos == -1)
            break;  // 还没有完整行

        QByteArray line = m_buffer.left(pos).trimmed();
        m_buffer.remove(0, pos + 1);

        if (!line.isEmpty()) {
            processLine(QString::fromUtf8(line));
        }
        // 空行表示事件结束（SSE 规范），但我们已经逐行处理了
    }
}

void SSEClient::processLine(const QString& line)
{
    // SSE 格式: "data: content"
    if (!line.startsWith("data: ")) {
        // 忽略注释行（以 : 开头）或其他非 data 行
        return;
    }

    QString data = line.mid(6);  // 去掉 "data: " 前缀

    // 检查结束标志
    if (data == "[DONE]") {
        emit streamFinished();
        return;
    }

    // 解析 JSON
    QJsonDocument doc = QJsonDocument::fromJson(data.toUtf8());
    if (doc.isNull() || !doc.isObject()) {
        // 某些情况可能出现非 JSON 数据，忽略
        return;
    }

    QJsonObject root = doc.object();

    // DeepSeek 错误响应处理
    if (root.contains("error")) {
        QJsonObject err = root["error"].toObject();
        QString msg = err["message"].toString();
        emit errorReceived(msg);
        return;
    }

    // choices 数组
    QJsonArray choices = root["choices"].toArray();
    if (choices.isEmpty())
        return;

    QJsonObject choice = choices[0].toObject();

    // finish_reason 检查
    QString finishReason = choice["finish_reason"].toString();
    if (!finishReason.isEmpty() && finishReason != "null") {
        // 流结束（但不是通过 [DONE] 信号）
        // 有些实现会在这里发 finish_reason: "stop"
    }

    // delta 内容
    QJsonObject delta = choice["delta"].toObject();
    if (delta.contains("content")) {
        QString content = delta["content"].toString();
        if (!content.isEmpty()) {
            emit textReceived(content);
        }
    }
}
