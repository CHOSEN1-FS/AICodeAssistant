#ifndef VECTORSTORE_H
#define VECTORSTORE_H

#include <QString>
#include <QVector>
#include <QList>
#include <QPair>
#include <QMutex>
#include "CodeSplitter.h"

struct IndexEntry {
    CodeChunk chunk;
    QVector<float> embedding;
};

class VectorStore {
public:
    VectorStore();

    void addEntry(const IndexEntry& entry);
    void addEntries(const QList<IndexEntry>& entries);
    void removeEntries(const QString& filePath);
    void clear();

    struct SearchResult {
        CodeChunk chunk;
        float score;
    };
    QList<SearchResult> search(const QVector<float>& queryEmbedding, int topK = 5) const;

    int size() const { return m_entries.size(); }
    bool isEmpty() const { return m_entries.isEmpty(); }

    bool save(const QString& filePath) const;
    bool load(const QString& filePath);

private:
    static float cosineSimilarity(const QVector<float>& a, const QVector<float>& b);
    QList<IndexEntry> m_entries;
    mutable QMutex m_mutex;
};

#endif
