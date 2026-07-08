#include "CodeSplitter.h"
#include <QFile>
#include <QRegularExpression>
#include <QDir>

CodeSplitter::CodeSplitter()
{
}

QString CodeSplitter::detectLanguage(const QString& extension)
{
    static const QHash<QString, QString> langMap = {
        {"c", "c"}, {"h", "c"}, {"cpp", "cpp"}, {"hpp", "cpp"},
        {"cc", "cpp"}, {"cxx", "cpp"}, {"hxx", "cpp"}, {"cs", "csharp"},
        {"java", "java"}, {"kt", "kotlin"}, {"swift", "swift"},
        {"py", "python"}, {"js", "javascript"}, {"ts", "typescript"},
        {"jsx", "javascript"}, {"tsx", "typescript"},
        {"html", "html"}, {"css", "css"}, {"go", "go"}, {"rs", "rust"},
        {"rb", "ruby"}, {"php", "php"}, {"sql", "sql"}, {"sh", "bash"},
        {"yaml", "yaml"}, {"yml", "yaml"}, {"json", "json"}, {"xml", "xml"},
        {"md", "markdown"}, {"cmake", "cmake"}, {"qml", "qml"}
    };
    return langMap.value(extension.toLower(), "");
}

QList<CodeChunk> CodeSplitter::splitFile(const QString& filePath)
{
    QList<CodeChunk> chunks;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return chunks;

    QFileInfo fi(filePath);
    QString content = QString::fromUtf8(file.readAll());
    file.close();

    if (content.trimmed().isEmpty())
        return chunks;

    return splitByFunctions(content, filePath, fi.fileName(), detectLanguage(fi.suffix()));
}

QList<CodeChunk> CodeSplitter::splitByFunctions(const QString& content,
                                                  const QString& filePath,
                                                  const QString& fileName,
                                                  const QString& language)
{
    QList<CodeChunk> chunks;
    QStringList lines = content.split('\n');
    int totalLines = lines.size();

    // 对于小文件（< 20 行），整个作为一个块
    if (totalLines <= m_maxLines) {
        CodeChunk chunk;
        chunk.filePath = filePath;
        chunk.fileName = fileName;
        chunk.language = language;
        chunk.startLine = 1;
        chunk.endLine = totalLines;
        chunk.chunkId = filePath + ":1";
        for (int i = 0; i < totalLines; ++i) {
            if (i > 0) chunk.content += "\n";
            chunk.content += lines[i];
        }
        chunks.append(chunk);
        return chunks;
    }

    // 按空行分割成段落，每个段落作为一个候选块
    // 然后将相邻段落合并成不超过 m_maxLines 的块
    QList<int> blockStartLines;
    QList<int> blockEndLines;
    QList<QString> blockContents;

    int currentStart = 0;
    for (int i = 0; i < totalLines; ++i) {
        // 找到空行或函数签名作为分割点
        if (lines[i].trimmed().isEmpty() && i > currentStart) {
            // 检查前面几行是否是函数/类定义
            bool isFunction = false;
            for (int j = qMax(currentStart, i - 3); j < i; ++j) {
                QString trimmed = lines[j].trimmed();
                if (trimmed.endsWith('{') || trimmed.endsWith(')')
                    || trimmed.contains("class ") || trimmed.contains("struct ")
                    || trimmed.contains("void ") || trimmed.contains("int ")
                    || trimmed.contains("QString ") || trimmed.startsWith("//")
                    || trimmed.startsWith("/*")) {
                    isFunction = true;
                    break;
                }
            }

            // 如果当前段落够长了就切分
            if (isFunction && (i - currentStart) > 3) {
                QString blockContent;
                for (int k = currentStart; k < i; ++k) {
                    if (k > currentStart) blockContent += "\n";
                    blockContent += lines[k];
                }
                blockStartLines.append(currentStart);
                blockEndLines.append(i - 1);
                blockContents.append(blockContent);
                currentStart = i + 1;
            }
        }
    }

    // 最后一段
    if (currentStart < totalLines) {
        QString blockContent;
        for (int k = currentStart; k < totalLines; ++k) {
            if (k > currentStart) blockContent += "\n";
            blockContent += lines[k];
        }
        blockStartLines.append(currentStart);
        blockEndLines.append(totalLines - 1);
        blockContents.append(blockContent);
    }

    // 如果没分出块，按 m_maxLines 行数均匀切分
    if (blockContents.isEmpty()) {
        for (int start = 0; start < totalLines; start += m_maxLines) {
            int end = qMin(start + m_maxLines, totalLines);
            QString blockContent;
            for (int i = start; i < end; ++i) {
                if (i > start) blockContent += "\n";
                blockContent += lines[i];
            }
            blockStartLines.append(start);
            blockEndLines.append(end - 1);
            blockContents.append(blockContent);
        }
    }

    // 构建输出
    for (int i = 0; i < blockContents.size(); ++i) {
        CodeChunk chunk;
        chunk.filePath = filePath;
        chunk.fileName = fileName;
        chunk.language = language;
        chunk.startLine = blockStartLines[i] + 1;
        chunk.endLine = blockEndLines[i] + 1;
        chunk.chunkId = filePath + ":" + QString::number(chunk.startLine);
        chunk.content = blockContents[i];
        chunks.append(chunk);
    }

    return chunks;
}
