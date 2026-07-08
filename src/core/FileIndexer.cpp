#include "FileIndexer.h"
#include <QFileInfo>
#include <QDebug>

// ============================
//  FileIndexerWorker
// ============================

FileIndexerWorker::FileIndexerWorker(const QString& rootPath,
                                     const QStringList& extensions,
                                     QObject* parent)
    : QObject(parent)
    , m_rootPath(rootPath)
    , m_extensions(extensions)
{
}

void FileIndexerWorker::process()
{
    if (m_rootPath.isEmpty()) {
        emit errorOccurred(QStringLiteral("目录路径为空"));
        emit finished();
        return;
    }

    QDir rootDir(m_rootPath);
    if (!rootDir.exists()) {
        emit errorOccurred(QStringLiteral("目录不存在: %1").arg(m_rootPath));
        emit finished();
        return;
    }

    m_fileCount = 0;
    scanDirectory(rootDir);

    emit finished();
}

void FileIndexerWorker::scanDirectory(const QDir& dir)
{
    // 跳过隐藏目录和常见非代码目录
    QString dirName = dir.dirName();
    if (dirName.startsWith('.') || dirName == "node_modules"
        || dirName == "__pycache__" || dirName == ".git"
        || dirName == "venv" || dirName == ".venv"
        || dirName == "build" || dirName == "dist"
        || dirName == ".build" || dirName == "Debug"
        || dirName == "Release" || dirName == "x64") {
        return;
    }

    // 扫描文件
    QStringList filters;
    // 如果指定了扩展名过滤，使用指定的；否则扫所有（但仍会检测语言）
    if (!m_extensions.isEmpty()) {
        for (const auto& ext : m_extensions) {
            filters << ("*." + ext);
        }
    }

    QFileInfoList fileList;
    if (!filters.isEmpty()) {
        QDir::Filters dirFilters = QDir::Files | QDir::NoDotAndDotDot;
        fileList = dir.entryInfoList(filters, dirFilters);
    } else {
        // 不指定过滤器时扫全部文件
        QDir::Filters dirFilters = QDir::Files | QDir::NoDotAndDotDot;
        fileList = dir.entryInfoList(dirFilters);
    }

    for (const auto& fi : fileList) {
        if (QThread::currentThread()->isInterruptionRequested())
            return;

        QString ext = fi.suffix().toLower();

        // 如果指定了扩展名但不在列表中则跳过
        if (!m_extensions.isEmpty() && !m_extensions.contains(ext))
            continue;

        // 跳过无扩展名的文件
        if (ext.isEmpty())
            continue;

        FileInfo info;
        info.filePath = fi.absoluteFilePath();
        info.fileName = fi.fileName();
        info.extension = ext;
        info.fileSize = fi.size();
        info.language = detectLanguage(ext);

        m_fileCount++;
        emit fileFound(info);
        emit progressUpdated(m_fileCount);
    }

    // 递归子目录
    QDir::Filters dirFilters = QDir::Dirs | QDir::NoDotAndDotDot;
    QFileInfoList dirs = dir.entryInfoList(dirFilters);
    for (const auto& d : dirs) {
        if (QThread::currentThread()->isInterruptionRequested())
            return;
        scanDirectory(QDir(d.absoluteFilePath()));
    }
}

QString FileIndexerWorker::detectLanguage(const QString& extension) const
{
    static const QHash<QString, QString> langMap = {
        // C 家族
        {"c",    "C"},
        {"h",    "C"},
        {"cpp",  "C++"},
        {"hpp",  "C++"},
        {"cc",   "C++"},
        {"cxx",  "C++"},
        {"hxx",  "C++"},

        // C#
        {"cs",   "C#"},

        // Java & Kotlin
        {"java", "Java"},
        {"kt",   "Kotlin"},
        {"kts",  "Kotlin"},

        // Swift & ObjC
        {"swift", "Swift"},
        {"m",    "Objective-C"},
        {"mm",   "Objective-C++"},

        // Python
        {"py",   "Python"},

        // JavaScript & TypeScript
        {"js",   "JavaScript"},
        {"ts",   "TypeScript"},
        {"jsx",  "React JSX"},
        {"tsx",  "React TSX"},

        // Web
        {"html", "HTML"},
        {"css",  "CSS"},
        {"scss", "SCSS"},
        {"less", "Less"},
        {"vue",  "Vue"},

        // Go
        {"go",   "Go"},

        // Rust
        {"rs",   "Rust"},

        // Ruby
        {"rb",   "Ruby"},

        // PHP
        {"php",  "PHP"},

        // Shell
        {"sh",   "Shell"},
        {"bash", "Shell"},
        {"zsh",  "Shell"},

        // Others
        {"sql",  "SQL"},
        {"yaml", "YAML"},
        {"yml",  "YAML"},
        {"json", "JSON"},
        {"xml",  "XML"},
        {"md",   "Markdown"},
        {"cmake","CMake"},
        {"qml",  "QML"},
    };

    return langMap.value(extension, extension.toUpper());
}

// ============================
//  FileIndexer
// ============================

FileIndexer::FileIndexer(QObject* parent)
    : QObject(parent)
{
}

FileIndexer::~FileIndexer()
{
    stopIndex();
}

void FileIndexer::startIndex(const QString& rootPath,
                              const QStringList& extensions)
{
    if (m_running)
        stopIndex();

    m_running = true;
    m_workerThread = new QThread(this);
    m_worker = new FileIndexerWorker(rootPath, extensions);
    m_worker->moveToThread(m_workerThread);

    // 连接信号
    connect(m_workerThread, &QThread::started, m_worker, &FileIndexerWorker::process);
    connect(m_worker, &FileIndexerWorker::fileFound, this, &FileIndexer::fileFound);
    connect(m_worker, &FileIndexerWorker::progressUpdated, this, &FileIndexer::progressUpdated);
    connect(m_worker, &FileIndexerWorker::errorOccurred, this, &FileIndexer::errorOccurred);

    connect(m_worker, &FileIndexerWorker::finished, this, [this]() {
        m_running = false;
        if (m_workerThread) {
            m_workerThread->quit();
            m_workerThread->wait();
        }
        if (m_worker) {
            m_worker->deleteLater();
            m_worker = nullptr;
        }
        emit indexingFinished();
    });

    connect(m_workerThread, &QThread::finished, m_workerThread, &QObject::deleteLater);

    m_workerThread->start();
}

void FileIndexer::stopIndex()
{
    if (m_running && m_workerThread) {
        m_workerThread->requestInterruption();
        m_workerThread->quit();
        m_workerThread->wait(3000);
    }

    if (m_worker) {
        m_worker->deleteLater();
        m_worker = nullptr;
    }
    if (m_workerThread) {
        m_workerThread->deleteLater();
        m_workerThread = nullptr;
    }
    m_running = false;
}

QStringList FileIndexer::defaultCodeExtensions()
{
    return {
        "c", "h", "cpp", "hpp", "cc", "cxx", "hxx",
        "cs", "java", "kt", "kts", "swift", "m", "mm",
        "py", "js", "ts", "jsx", "tsx",
        "html", "css", "scss", "less", "vue",
        "go", "rs", "rb", "php",
        "sh", "bash", "zsh",
        "sql", "yaml", "yml", "json", "xml", "md",
        "cmake", "qml"
    };
}
