#include "EmbeddingClient.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QtMath>
#include <QDebug>

// ================================================================
// EmbeddingClient — 调用 SiliconFlow Embeddings API
// 兼容 OpenAI 格式，国内直连，BGE 系列模型免费使用
// 模型: BAAI/bge-m3（8192 tokens，免费，多语言）
// ================================================================

// 截断超长文本，防止 API 400 错误
static QString truncateText(const QString& text, int maxChars = 6000) {
    if (text.length() <= maxChars) return text;
    return text.left(maxChars) + "\n... [已截断]";
}

EmbeddingClient::EmbeddingClient(QObject* parent)
    : QObject(parent)
    , m_network(new QNetworkAccessManager(this))
    , m_cache(10000)
{
}

void EmbeddingClient::setApiKey(const QString& apiKey)
{
    m_apiKey = apiKey;
}

void EmbeddingClient::embed(const QString& text)
{
    if (m_apiKey.isEmpty()) {
        emit errorOccurred("API Key 未设置");
        return;
    }

    QVector<float>* cached = m_cache.object(text);
    if (cached) {
        emit embeddingReady(text, *cached);
        return;
    }

    QJsonObject body;
    body["model"] = m_model;

    // 单条输入：API 接受字符串或数组
    QString truncated = truncateText(text);
    body["input"] = truncated;

    QUrl url(m_apiUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + m_apiKey).toUtf8());

    QNetworkReply* reply = m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, text]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred("嵌入请求失败: " + reply->errorString());
            return;
        }
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        if (root.contains("error")) {
            emit errorOccurred("API 错误: " + root["error"].toObject()["message"].toString());
            return;
        }
        QJsonArray data = root["data"].toArray();
        if (data.isEmpty()) {
            emit errorOccurred("嵌入返回数据为空");
            return;
        }
        QJsonArray vecArr = data[0].toObject()["embedding"].toArray();
        QVector<float> vector;
        vector.reserve(vecArr.size());
        for (const auto& v : vecArr)
            vector.append(static_cast<float>(v.toDouble()));

        m_cache.insert(text, new QVector<float>(vector));
        emit embeddingReady(text, vector);
    });
}

void EmbeddingClient::embedBatch(const QStringList& texts)
{
    if (m_apiKey.isEmpty()) {
        emit errorOccurred("API Key 未设置");
        return;
    }

    QStringList uncached;
    QList<QPair<QString, QVector<float>>> cachedResults;
    for (const auto& t : texts) {
        QVector<float>* v = m_cache.object(t);
        if (v)
            cachedResults.append({t, *v});
        else
            uncached.append(t);
    }

    if (uncached.isEmpty()) {
        emit batchReady(cachedResults);
        return;
    }

    QJsonObject body;
    body["model"] = m_model;
    QJsonArray input;
    for (const auto& t : uncached)
        input.append(truncateText(t));
    body["input"] = input;

    QUrl url(m_apiUrl);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", ("Bearer " + m_apiKey).toUtf8());

    QNetworkReply* reply = m_network->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, uncached, cachedResults]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit errorOccurred("批量嵌入请求失败: " + reply->errorString());
            return;
        }
        QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        QJsonObject root = doc.object();
        if (root.contains("error")) {
            emit errorOccurred("API 错误: " + root["error"].toObject()["message"].toString());
            return;
        }
        QJsonArray data = root["data"].toArray();

        QList<QPair<QString, QVector<float>>> results = cachedResults;
        for (int i = 0; i < data.size() && i < uncached.size(); ++i) {
            QJsonArray vecArr = data[i].toObject()["embedding"].toArray();
            QVector<float> vector;
            vector.reserve(vecArr.size());
            for (const auto& v : vecArr)
                vector.append(static_cast<float>(v.toDouble()));
            m_cache.insert(uncached[i], new QVector<float>(vector));
            results.append({uncached[i], vector});
        }
        emit batchReady(results);
    });
}

void EmbeddingClient::cancel()
{
    m_network->disconnect();
}

// ================================================================
// BM25Search — 纯文本关键词检索引擎（离线 fallback）
// ================================================================

BM25Search::BM25Search(QObject* parent)
    : QObject(parent)
{
}

void BM25Search::addDocument(const QString& docId, const QString& content,
                              const QString& filePath, const QString& fileName,
                              const QString& language, int startLine, int endLine)
{
    DocInfo info;
    info.content = content;
    info.filePath = filePath;
    info.fileName = fileName;
    info.language = language;
    info.startLine = startLine;
    info.endLine = endLine;

    QStringList tokens = tokenize(content);
    info.length = tokens.size();
    for (const auto& t : tokens)
        info.termFreq[t]++;

    m_df.clear();
    m_docs[docId] = info;
}

void BM25Search::removeFile(const QString& filePath)
{
    QStringList toRemove;
    for (auto it = m_docs.begin(); it != m_docs.end(); ++it) {
        if (it.value().filePath == filePath)
            toRemove.append(it.key());
    }
    for (const auto& id : toRemove)
        m_docs.remove(id);
    m_df.clear();
}

void BM25Search::clear()
{
    m_docs.clear();
    m_df.clear();
}

QList<BM25Search::SearchResult> BM25Search::search(const QString& query, int topK) const
{
    if (m_docs.isEmpty() || query.trimmed().isEmpty()) return {};

    QStringList queryTokens = tokenize(query);
    if (queryTokens.isEmpty()) return {};

    int N = m_docs.size();
    float avgLen = avgDocLen();

    if (m_df.isEmpty()) {
        for (const auto& doc : m_docs) {
            QSet<QString> uniqueTerms;
            for (const auto& t : tokenize(doc.content))
                uniqueTerms.insert(t);
            for (const auto& t : uniqueTerms)
                m_df[t]++;
        }
    }

    QList<QPair<float, QString>> scores;
    for (auto it = m_docs.begin(); it != m_docs.end(); ++it) {
        float score = 0.0f;
        for (const auto& qt : queryTokens) {
            int tf = it.value().termFreq.value(qt, 0);
            if (tf == 0) continue;
            int df = m_df.value(qt, 1);
            float idf = qLn((N - df + 0.5f) / (df + 0.5f) + 1.0f);
            float numerator = tf * (m_k1 + 1.0f);
            float denominator = tf + m_k1 * (1.0f - m_b + m_b * it.value().length / avgLen);
            score += idf * numerator / denominator;
        }
        if (score > 0)
            scores.append({score, it.key()});
    }

    std::sort(scores.begin(), scores.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });

    QList<SearchResult> results;
    for (int i = 0; i < qMin(topK, scores.size()); ++i) {
        const auto& doc = m_docs[scores[i].second];
        SearchResult r;
        r.docId = scores[i].second;
        r.content = doc.content;
        r.filePath = doc.filePath;
        r.fileName = doc.fileName;
        r.language = doc.language;
        r.startLine = doc.startLine;
        r.endLine = doc.endLine;
        r.score = scores[i].first;
        results.append(r);
    }
    return results;
}

float BM25Search::avgDocLen() const
{
    if (m_docs.isEmpty()) return 100.0f;
    long long total = 0;
    for (const auto& d : m_docs) total += d.length;
    return static_cast<float>(total) / m_docs.size();
}

QStringList BM25Search::tokenize(const QString& text)
{
    QStringList tokens;
    QString current;
    for (const QChar& c : text) {
        if (c.isLetterOrNumber() || c == '_') {
            current += c;
        } else {
            if (!current.isEmpty()) {
                if (current.length() > 1 || current[0].isLetterOrNumber())
                    tokens.append(current.toLower());
                current.clear();
            }
            if (c.unicode() > 0x4E00 && c.unicode() < 0x9FFF)
                tokens.append(QString(c));
        }
    }
    if (!current.isEmpty() && (current.length() > 1 || current[0].isLetterOrNumber()))
        tokens.append(current.toLower());
    return tokens;
}
