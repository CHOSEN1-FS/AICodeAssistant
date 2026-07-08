#include "VectorStore.h"
#include <QFile>
#include <QDataStream>
#include <QtMath>
#include <QDebug>

VectorStore::VectorStore()
{
}

void VectorStore::addEntry(const IndexEntry& entry)
{
    QMutexLocker locker(&m_mutex);
    // 如果已存在相同 chunkId，替换
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].chunk.chunkId == entry.chunk.chunkId) {
            m_entries[i] = entry;
            return;
        }
    }
    m_entries.append(entry);
}

void VectorStore::addEntries(const QList<IndexEntry>& entries)
{
    QMutexLocker locker(&m_mutex);
    for (const auto& e : entries) {
        bool found = false;
        for (int i = 0; i < m_entries.size(); ++i) {
            if (m_entries[i].chunk.chunkId == e.chunk.chunkId) {
                m_entries[i] = e;
                found = true;
                break;
            }
        }
        if (!found)
            m_entries.append(e);
    }
}

void VectorStore::removeEntries(const QString& filePath)
{
    QMutexLocker locker(&m_mutex);
    m_entries.erase(
        std::remove_if(m_entries.begin(), m_entries.end(),
                       [&](const IndexEntry& e) { return e.chunk.filePath == filePath; }),
        m_entries.end());
}

void VectorStore::clear()
{
    QMutexLocker locker(&m_mutex);
    m_entries.clear();
}

QList<VectorStore::SearchResult> VectorStore::search(const QVector<float>& queryEmbedding, int topK) const
{
    QMutexLocker locker(&m_mutex);
    if (m_entries.isEmpty() || queryEmbedding.isEmpty())
        return {};

    // 计算所有相似度
    QList<QPair<float, int>> scores;
    for (int i = 0; i < m_entries.size(); ++i) {
        float sim = cosineSimilarity(queryEmbedding, m_entries[i].embedding);
        scores.append({sim, i});
    }

    // 排序取 topK
    std::sort(scores.begin(), scores.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });

    QList<SearchResult> results;
    for (int i = 0; i < qMin(topK, scores.size()); ++i) {
        if (scores[i].first < 0.1f) break;  // 相似度太低就不返回
        SearchResult r;
        r.chunk = m_entries[scores[i].second].chunk;
        r.score = scores[i].first;
        results.append(r);
    }
    return results;
}

float VectorStore::cosineSimilarity(const QVector<float>& a, const QVector<float>& b)
{
    if (a.size() != b.size() || a.isEmpty())
        return 0.0f;

    double dot = 0.0, normA = 0.0, normB = 0.0;
    for (int i = 0; i < a.size(); ++i) {
        dot += a[i] * b[i];
        normA += a[i] * a[i];
        normB += b[i] * b[i];
    }
    if (normA < 1e-10 || normB < 1e-10)
        return 0.0f;
    return static_cast<float>(dot / (qSqrt(normA) * qSqrt(normB)));
}

bool VectorStore::save(const QString& filePath) const
{
    QMutexLocker locker(&m_mutex);
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly))
        return false;

    QDataStream out(&file);
    out << (qint32)m_entries.size();
    for (const auto& e : m_entries) {
        out << e.chunk.filePath << e.chunk.fileName << e.chunk.language
            << (qint32)e.chunk.startLine << (qint32)e.chunk.endLine
            << e.chunk.content << e.chunk.chunkId;
        out << (qint32)e.embedding.size();
        for (float v : e.embedding)
            out << v;
    }
    file.close();
    return true;
}

bool VectorStore::load(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    QMutexLocker locker(&m_mutex);
    m_entries.clear();

    QDataStream in(&file);
    qint32 count;
    in >> count;
    for (int i = 0; i < count; ++i) {
        IndexEntry e;
        qint32 sl, el, vecSize;
        in >> e.chunk.filePath >> e.chunk.fileName >> e.chunk.language
           >> sl >> el >> e.chunk.content >> e.chunk.chunkId;
        e.chunk.startLine = sl;
        e.chunk.endLine = el;
        in >> vecSize;
        e.embedding.resize(vecSize);
        for (int j = 0; j < vecSize; ++j)
            in >> e.embedding[j];
        m_entries.append(e);
    }
    file.close();
    return true;
}
