#ifndef EMBEDDINGCLIENT_H
#define EMBEDDINGCLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QVector>
#include <QCache>
#include <QPair>

class EmbeddingClient : public QObject {
    Q_OBJECT
public:
    explicit EmbeddingClient(QObject* parent = nullptr);

    void setApiKey(const QString& apiKey);
    void setApiUrl(const QString& url) { m_apiUrl = url; }
    void setModel(const QString& model) { m_model = model; }

    void embed(const QString& text);
    void embedBatch(const QStringList& texts);
    void cancel();

signals:
    void embeddingReady(const QString& text, const QVector<float>& vector);
    void batchReady(const QList<QPair<QString, QVector<float>>>& results);
    void errorOccurred(const QString& error);

private:
    QNetworkAccessManager* m_network;
    QString m_apiKey;
    QString m_apiUrl = "https://api.siliconflow.cn/v1/embeddings";
    QString m_model = "BAAI/bge-m3";  // 8192 tokens，免费，多语言
    QCache<QString, QVector<float>> m_cache;
};

// BM25Search 保留作为 fallback 选项（断网时使用）
class BM25Search : public QObject {
    Q_OBJECT
public:
    explicit BM25Search(QObject* parent = nullptr);

    struct SearchResult {
        QString docId;
        QString content;
        QString filePath;
        QString fileName;
        QString language;
        int startLine = 0;
        int endLine = 0;
        float score = 0.0f;
    };

    void addDocument(const QString& docId, const QString& content,
                     const QString& filePath = "", const QString& fileName = "",
                     const QString& language = "",
                     int startLine = 0, int endLine = 0);
    void removeFile(const QString& filePath);
    void clear();
    QList<SearchResult> search(const QString& query, int topK = 5) const;
    int documentCount() const { return m_docs.size(); }

private:
    struct DocInfo {
        QString content, filePath, fileName, language;
        int startLine = 0, endLine = 0, length = 0;
        QMap<QString, int> termFreq;
    };
    static QStringList tokenize(const QString& text);
    float avgDocLen() const;
    QMap<QString, DocInfo> m_docs;
    mutable QMap<QString, int> m_df;
    float m_k1 = 1.5f, m_b = 0.75f;
};

#endif
