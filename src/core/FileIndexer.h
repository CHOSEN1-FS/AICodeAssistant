#ifndef FILEINDEXER_H
#define FILEINDEXER_H

#include <QObject>
#include <QThread>
#include <QStringList>
#include <QDir>

struct FileInfo {
    QString filePath;
    QString fileName;
    QString extension;
    qint64  fileSize = 0;
    QString language;   // 编程语言名称

    bool isValid() const { return !filePath.isEmpty(); }
};

class FileIndexerWorker : public QObject {
    Q_OBJECT
public:
    explicit FileIndexerWorker(const QString& rootPath,
                               const QStringList& extensions,
                               QObject* parent = nullptr);

public slots:
    void process();

signals:
    void fileFound(const FileInfo& info);
    void progressUpdated(int filesFound);
    void finished();
    void errorOccurred(const QString& error);

private:
    void scanDirectory(const QDir& dir);
    QString detectLanguage(const QString& extension) const;

    QString m_rootPath;
    QStringList m_extensions;
    int m_fileCount = 0;
};

class FileIndexer : public QObject {
    Q_OBJECT
public:
    explicit FileIndexer(QObject* parent = nullptr);
    ~FileIndexer();

    void startIndex(const QString& rootPath,
                    const QStringList& extensions = QStringList());
    void stopIndex();
    bool isRunning() const { return m_running; }

    // 获取常用代码文件扩展名
    static QStringList defaultCodeExtensions();

signals:
    void fileFound(const FileInfo& info);
    void progressUpdated(int filesFound);
    void indexingFinished();
    void errorOccurred(const QString& error);

private:
    QThread* m_workerThread = nullptr;
    FileIndexerWorker* m_worker = nullptr;
    bool m_running = false;
};

#endif // FILEINDEXER_H
