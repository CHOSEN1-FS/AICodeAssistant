#ifndef RAGSERVICE_H
#define RAGSERVICE_H

#include <QObject>
#include <QString>
#include "CodeSplitter.h"
#include "EmbeddingClient.h"
#include "VectorStore.h"

class RAGService : public QObject {
    Q_OBJECT
public:
    explicit RAGService(QObject* parent = nullptr);

    // 设置 Embedding API Key（SiliconFlow），为空则自动降级为 BM25 关键词检索
    void setApiKey(const QString& key);

    // 索引项目（异步）
    void indexProject(const QString& projectPath);

    // 增量更新单个文件
    void updateFile(const QString& filePath);

    // 检索并组装上下文（异步）
    void retrieveContext(const QString& query);

    // 状态
    bool isIndexing() const { return m_indexing; }
    bool isReady() const { return m_vectorStore.size() > 0; }
    int indexedFileCount() const { return m_indexedFiles; }
    int indexedChunkCount() const { return m_vectorStore.size(); }

signals:
    void indexingProgress(int current, int total);
    void indexingFile(const QString& fileName);
    void indexingFinished(int fileCount, int chunkCount);
    void retrievalReady(const QString& context, const QList<VectorStore::SearchResult>& results);
    void errorOccurred(const QString& error);

private slots:
    void onEmbeddingReady(const QString& text, const QVector<float>& vector);
    void onBatchReady(const QList<QPair<QString, QVector<float>>>& results);
    void onEmbeddingError(const QString& error);

private:
    void processNextFile();

    CodeSplitter m_splitter;
    EmbeddingClient* m_embedder;
    BM25Search* m_bm25;  // 离线降级方案
    VectorStore m_vectorStore;
    bool m_useSemanticSearch = true;  // true=向量检索, false=BM25

    bool m_indexing = false;
    int m_indexedFiles = 0;
    QStringList m_pendingFiles;
    QString m_currentProject;

    // 检索状态
    QString m_pendingQuery;
    bool m_waitingForRetrieval = false;

    // 嵌入缓冲
    struct PendingItem {
        CodeChunk chunk;
        QString text;
    };
    QList<PendingItem> m_pendingItems;
};

#endif
