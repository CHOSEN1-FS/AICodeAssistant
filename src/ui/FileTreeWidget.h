#ifndef FILETREEWIDGET_H
#define FILETREEWIDGET_H

#include <QWidget>
#include <QTreeWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QSet>
#include "FileIndexer.h"

/**
 * FileTreeWidget - 项目文件浏览器
 *
 * 显示项目目录结构，支持选择文件来分析
 */
class FileTreeWidget : public QWidget {
    Q_OBJECT
public:
    explicit FileTreeWidget(QWidget* parent = nullptr);

    // 加载目录文件树
    void loadDirectory(const QString& path);

    // 获取当前选中的文件路径
    QString selectedFilePath() const;

    // ★ 获取当前浏览的目录路径
    QString currentDirectory() const { return m_currentPath.isEmpty() ? m_pathEdit->text().trimmed() : m_currentPath; }

    // 清空文件树
    void clearTree();

signals:
    void fileSelected(const FileInfo& info);
    void directoryChanged(const QString& path);
    void indexingStarted();
    void indexingFinished(int fileCount);
    void indexingError(const QString& error);

private slots:
    void onFileFound(const FileInfo& info);
    void onIndexingFinished();
    void onBrowseClicked();

private:
    void setupUi();
    void addFileToTree(const FileInfo& info);

    QLineEdit* m_pathEdit = nullptr;
    QPushButton* m_browseBtn = nullptr;
    QPushButton* m_indexBtn = nullptr;
    QTreeWidget* m_treeWidget = nullptr;
    QLabel* m_statusLabel = nullptr;

    FileIndexer* m_indexer = nullptr;
    QString m_currentPath;
    int m_fileCount = 0;

    // 扩展名过滤器
    QSet<QString> m_codeExtensions;
};

#endif // FILETREEWIDGET_H
