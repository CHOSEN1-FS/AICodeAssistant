#include "RAGService.h"
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QDebug>

RAGService::RAGService(QObject* parent)
    : QObject(parent)
    , m_embedder(new EmbeddingClient(this))
    , m_bm25(new BM25Search(this))
{
    connect(m_embedder, &EmbeddingClient::embeddingReady, this, &RAGService::onEmbeddingReady);
    connect(m_embedder, &EmbeddingClient::batchReady, this, &RAGService::onBatchReady);
    connect(m_embedder, &EmbeddingClient::errorOccurred, this, &RAGService::onEmbeddingError);
}

void RAGService::setApiKey(const QString& key)
{
    m_embedder->setApiKey(key);
    m_useSemanticSearch = !key.isEmpty();
}

void RAGService::indexProject(const QString& projectPath)
{
    if (m_indexing) return;

    m_currentProject = projectPath;
    m_indexing = true;
    m_indexedFiles = 0;

    QStringList exts = {"c","h","cpp","hpp","cc","cxx","hxx","cs","java",
                        "kt","kts","swift","m","mm","py","js","ts","jsx",
                        "tsx","html","css","scss","go","rs","rb","php",
                        "sh","sql","yaml","yml","json","xml","md","cmake","qml"};
    m_pendingFiles.clear();

    QDirIterator it(projectPath, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QString fp = it.next();
        QString ext = QFileInfo(fp).suffix().toLower();
        if (fp.contains("/.") || fp.contains("/node_modules/")
            || fp.contains("/__pycache__/") || fp.contains("/.git/")
            || fp.contains("venv/") || fp.contains("build/")
            || fp.contains("Debug/") || fp.contains("Release/"))
            continue;
        if (exts.contains(ext))
            m_pendingFiles.append(fp);
    }

    m_indexedFiles = 0;
    m_pendingItems.clear();

    if (m_useSemanticSearch) {
        m_vectorStore.clear();
    } else {
        m_bm25->clear();
    }

    emit indexingProgress(0, m_pendingFiles.size());
    if (m_pendingFiles.isEmpty()) {
        m_indexing = false;
        emit indexingFinished(0, 0);
        return;
    }

    processNextFile();
}

void RAGService::processNextFile()
{
    if (m_pendingFiles.isEmpty()) {
        if (m_useSemanticSearch && !m_pendingItems.isEmpty()) {
            QStringList texts;
            for (const auto& item : m_pendingItems)
                texts.append(item.text);
            m_embedder->embedBatch(texts);
        } else {
            m_indexing = false;
            int count = m_useSemanticSearch ? m_vectorStore.size() : m_bm25->documentCount();
            emit indexingFinished(m_indexedFiles, count);
        }
        return;
    }

    QString fp = m_pendingFiles.takeFirst();
    QString fileName = QFileInfo(fp).fileName();
    emit indexingFile(fileName);

    QList<CodeChunk> chunks = m_splitter.splitFile(fp);

    if (m_useSemanticSearch) {
        // 向量检索模式：收集 chunks 批量嵌入
        for (const auto& chunk : chunks)
            m_pendingItems.append({chunk, chunk.content});
    } else {
        // BM25 离线模式：直接索引入 BM25
        for (const auto& chunk : chunks) {
            m_bm25->addDocument(chunk.chunkId, chunk.content,
                                chunk.filePath, chunk.fileName, chunk.language,
                                chunk.startLine, chunk.endLine);
        }
    }

    m_indexedFiles++;
    emit indexingProgress(m_indexedFiles, m_indexedFiles + m_pendingFiles.size());

    if (m_useSemanticSearch && m_pendingItems.size() >= 100) {
        QStringList texts;
        for (const auto& item : m_pendingItems)
            texts.append(item.text);
        m_embedder->embedBatch(texts);
    } else {
        processNextFile();
    }
}

void RAGService::onBatchReady(const QList<QPair<QString, QVector<float>>>& results)
{
    for (int i = 0; i < results.size() && i < m_pendingItems.size(); ++i) {
        IndexEntry entry;
        entry.chunk = m_pendingItems[i].chunk;
        entry.embedding = results[i].second;
        m_vectorStore.addEntry(entry);
    }
    m_pendingItems.clear();

    if (m_pendingFiles.isEmpty()) {
        m_indexing = false;
        emit indexingFinished(m_indexedFiles, m_vectorStore.size());
    } else {
        processNextFile();
    }
}

void RAGService::onEmbeddingReady(const QString& text, const QVector<float>& vector)
{
    Q_UNUSED(text)
    if (m_waitingForRetrieval) {
        m_waitingForRetrieval = false;
        auto results = m_vectorStore.search(vector, 5);
        if (results.isEmpty()) {
            emit retrievalReady("", results);
            return;
        }
        QString context;
        for (const auto& r : results) {
            context += QString("📎 %1:%2-%3  (相似度 %4)\n")
                          .arg(r.chunk.filePath).arg(r.chunk.startLine).arg(r.chunk.endLine)
                          .arg(r.score, 0, 'f', 2);
            context += "```" + r.chunk.language + "\n" + r.chunk.content + "\n```\n\n";
        }
        emit retrievalReady(context, results);
    }
}

void RAGService::onEmbeddingError(const QString& error)
{
    if (m_indexing) {
        qWarning() << "嵌入错误，跳过批处理:" << error;
        m_pendingItems.clear();
        processNextFile();
    } else if (m_waitingForRetrieval) {
        m_waitingForRetrieval = false;
        // 语义检索失败，降级到 BM25
        if (m_bm25->documentCount() > 0 && !m_pendingQuery.isEmpty()) {
            auto results = m_bm25->search(m_pendingQuery, 5);
            QString context;
            for (const auto& r : results) {
                context += QString("📎 %1:%2-%3  (相关度 %4)\n")
                              .arg(r.filePath).arg(r.startLine).arg(r.endLine)
                              .arg(r.score, 0, 'f', 2);
                context += "```" + r.language + "\n" + r.content + "\n```\n\n";
            }
            emit retrievalReady(context, {});
        } else {
            emit errorOccurred("检索失败（已降级 BM25 也无结果）: " + error);
        }
    } else {
        emit errorOccurred(error);
    }
}

void RAGService::retrieveContext(const QString& query)
{
    m_pendingQuery = query;

    if (m_useSemanticSearch && m_vectorStore.size() > 0) {
        m_waitingForRetrieval = true;
        m_embedder->embed(query);
    } else if (m_bm25->documentCount() > 0) {
        // BM25 检索（同步）
        auto results = m_bm25->search(query, 5);
        QString context;
        for (const auto& r : results) {
            context += QString("📎 %1:%2-%3  (相关度 %4)\n")
                          .arg(r.filePath).arg(r.startLine).arg(r.endLine)
                          .arg(r.score, 0, 'f', 2);
            context += "```" + r.language + "\n" + r.content + "\n```\n\n";
        }
        emit retrievalReady(context, {});
    } else {
        emit retrievalReady("", {});
    }
}

void RAGService::updateFile(const QString& filePath)
{
    m_vectorStore.removeEntries(filePath);

    QList<CodeChunk> chunks = m_splitter.splitFile(filePath);
    if (chunks.isEmpty()) return;

    if (m_useSemanticSearch) {
        QStringList texts;
        for (const auto& c : chunks) texts.append(c.content);
        m_pendingItems.clear();
        for (const auto& c : chunks) m_pendingItems.append({c, c.content});
        m_embedder->embedBatch(texts);
    } else {
        for (const auto& chunk : chunks) {
            m_bm25->addDocument(chunk.chunkId, chunk.content,
                                chunk.filePath, chunk.fileName, chunk.language,
                                chunk.startLine, chunk.endLine);
        }
    }
}
