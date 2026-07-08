#ifndef CODESPLITTER_H
#define CODESPLITTER_H

#include <QString>
#include <QStringList>
#include <QList>
#include <QFileInfo>

struct CodeChunk {
    QString filePath;
    QString fileName;
    QString language;
    int     startLine = 0;
    int     endLine = 0;
    QString content;
    QString chunkId;
};

class CodeSplitter {
public:
    CodeSplitter();

    void setMaxChunkSize(int lines) { m_maxLines = lines; }

    QList<CodeChunk> splitFile(const QString& filePath);

    static QString detectLanguage(const QString& extension);

private:
    QList<CodeChunk> splitByFunctions(const QString& content,
                                       const QString& filePath,
                                       const QString& fileName,
                                       const QString& language);

    int m_maxLines = 100;
};

#endif
