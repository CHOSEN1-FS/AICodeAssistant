#include "FileTreeWidget.h"
#include <QFileDialog>
#include <QHeaderView>
#include <QApplication>

FileTreeWidget::FileTreeWidget(QWidget* parent)
    : QWidget(parent)
    , m_indexer(new FileIndexer(this))
{
    setupUi();

    // 默认代码文件扩展名
    QStringList exts = FileIndexer::defaultCodeExtensions();
    m_codeExtensions.clear();
    for (const auto& ext : exts) {
        m_codeExtensions.insert(ext);
    }

    // 连接索引信号
    connect(m_indexer, &FileIndexer::fileFound,
            this, &FileTreeWidget::onFileFound);
    connect(m_indexer, &FileIndexer::indexingFinished,
            this, &FileTreeWidget::onIndexingFinished);
    connect(m_indexer, &FileIndexer::errorOccurred,
            this, &FileTreeWidget::indexingError);
}

void FileTreeWidget::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);

    // 标题
    QLabel* title = new QLabel(QStringLiteral("📁 项目文件"), this);
    title->setStyleSheet("font-size: 15px; font-weight: 600; color: #6b5b4e; padding: 4px 0; background: transparent;");
    layout->addWidget(title);

    // 路径输入 + 浏览按钮
    QHBoxLayout* pathLayout = new QHBoxLayout;
    m_pathEdit = new QLineEdit(this);
    m_pathEdit->setPlaceholderText(QStringLiteral("输入项目目录路径..."));
    m_pathEdit->setStyleSheet(
        "QLineEdit {"
        "  border: 1px solid #f0e8e0;"
        "  border-radius: 6px;"
        "  padding: 6px 10px;"
        "  font-size: 13px;"
        "  color: #4a4a4a;"
        "  background-color: #ffffff;"
        "}"
    );
    pathLayout->addWidget(m_pathEdit, 1);

    m_browseBtn = new QPushButton(QStringLiteral("浏览..."), this);
    m_browseBtn->setObjectName("secondaryBtn");
    // 不设固定宽度，根据文字自动调整大小
    pathLayout->addWidget(m_browseBtn);

    layout->addLayout(pathLayout);

    // 索引按钮 + 状态
    QHBoxLayout* actionLayout = new QHBoxLayout;
    m_indexBtn = new QPushButton(QStringLiteral("扫描代码文件"), this);
    m_indexBtn->setObjectName("secondaryBtn");
    actionLayout->addWidget(m_indexBtn);

    m_statusLabel = new QLabel(this);
    m_statusLabel->setStyleSheet("font-size: 11px; color: #c0b0a0; background: transparent;");
    actionLayout->addWidget(m_statusLabel, 1);

    layout->addLayout(actionLayout);

    // 文件树
    m_treeWidget = new QTreeWidget(this);
    m_treeWidget->setHeaderLabels({QStringLiteral("文件"), QStringLiteral("语言")});
    m_treeWidget->setColumnWidth(0, 180);
    m_treeWidget->setColumnWidth(1, 60);
    m_treeWidget->setRootIsDecorated(true);
    m_treeWidget->setAnimated(true);
    m_treeWidget->setIndentation(16);
    m_treeWidget->setFrameShape(QFrame::NoFrame);
    m_treeWidget->setStyleSheet(
        "QTreeWidget { background: transparent; border: none; }"
        "QTreeWidget::item { padding: 4px 2px; border-radius: 4px; }"
        "QTreeWidget::item:selected { background: #e8f0fe; color: #1a73e8; }"
        "QTreeWidget::item:hover { background: #f1f3f4; }"
    );
    m_treeWidget->header()->setStretchLastSection(true);
    m_treeWidget->header()->setStyleSheet(
        "QHeaderView::section { background: transparent;"
        "  border: none; font-weight: 600; color: #666;"
        "  padding: 4px 0; }"
    );
    layout->addWidget(m_treeWidget, 1);

    // 信号连接
    connect(m_browseBtn, &QPushButton::clicked,
            this, &FileTreeWidget::onBrowseClicked);
    connect(m_indexBtn, &QPushButton::clicked, this, [this]() {
        QString path = m_pathEdit->text().trimmed();
        if (!path.isEmpty()) {
            loadDirectory(path);
        }
    });
    connect(m_pathEdit, &QLineEdit::returnPressed, this, [this]() {
        QString path = m_pathEdit->text().trimmed();
        if (!path.isEmpty()) {
            loadDirectory(path);
        }
    });

    // 双击文件发出信号
    connect(m_treeWidget, &QTreeWidget::itemDoubleClicked,
            this, [this](QTreeWidgetItem* item, int) {
        if (!item) return;
        QString filePath = item->data(0, Qt::UserRole).toString();
        if (!filePath.isEmpty()) {
            FileInfo info;
            info.filePath = filePath;
            info.fileName = item->text(0);
            info.language = item->text(1);
            emit fileSelected(info);
        }
    });
}

void FileTreeWidget::loadDirectory(const QString& path)
{
    // 清空现有树
    m_treeWidget->clear();
    m_currentPath = path;
    m_fileCount = 0;
    m_statusLabel->setText(QStringLiteral("正在扫描..."));
    m_indexBtn->setEnabled(false);

    emit indexingStarted();

    // 使用普通扩展名过滤
    QList<QString> exts = m_codeExtensions.values();
    QStringList extList;
    for (const auto& e : exts)
        extList << e;

    m_indexer->startIndex(path, extList);
}

void FileTreeWidget::clearTree()
{
    m_treeWidget->clear();
    m_statusLabel->clear();
    m_currentPath.clear();
}

QString FileTreeWidget::selectedFilePath() const
{
    QTreeWidgetItem* item = m_treeWidget->currentItem();
    if (item) {
        return item->data(0, Qt::UserRole).toString();
    }
    return QString();
}

void FileTreeWidget::onFileFound(const FileInfo& info)
{
    m_fileCount++;
    addFileToTree(info);
}

void FileTreeWidget::addFileToTree(const FileInfo& info)
{
    // 按目录层级创建树节点
    QString relativePath = info.filePath;
    if (!m_currentPath.isEmpty()) {
        if (relativePath.startsWith(m_currentPath)) {
            relativePath = relativePath.mid(m_currentPath.length() + 1);
        }
    }

    QStringList parts = relativePath.split('/');
    if (parts.isEmpty()) return;

    // 找到或创建目录节点
    QTreeWidgetItem* current = nullptr;
    QStringList currentParts;

    // 从文件名创建子节点
    QTreeWidgetItem* fileItem = new QTreeWidgetItem();
    fileItem->setText(0, parts.last());
    fileItem->setText(1, info.language);
    fileItem->setData(0, Qt::UserRole, info.filePath);
    fileItem->setToolTip(0, info.filePath);

    if (parts.size() > 1 && !info.fileName.isEmpty()) {
        // 有目录层级，尝试找父节点或创建
        QTreeWidgetItem* dirItem = nullptr;
        for (int i = 0; i < m_treeWidget->topLevelItemCount(); ++i) {
            if (m_treeWidget->topLevelItem(i)->text(0) == parts[0]) {
                dirItem = m_treeWidget->topLevelItem(i);
                break;
            }
        }
        if (!dirItem) {
            dirItem = new QTreeWidgetItem();
            dirItem->setText(0, parts[0]);
            dirItem->setText(1, "");
            m_treeWidget->addTopLevelItem(dirItem);
            dirItem->setExpanded(false);
        }
        dirItem->addChild(fileItem);
    } else {
        m_treeWidget->addTopLevelItem(fileItem);
    }
}

void FileTreeWidget::onIndexingFinished()
{
    m_statusLabel->setText(QStringLiteral("共 %1 个代码文件").arg(m_fileCount));
    m_indexBtn->setEnabled(true);

    // 展开目录
    for (int i = 0; i < m_treeWidget->topLevelItemCount(); ++i) {
        m_treeWidget->topLevelItem(i)->setExpanded(true);
    }

    emit indexingFinished(m_fileCount);
}

void FileTreeWidget::onBrowseClicked()
{
    QString dir = QFileDialog::getExistingDirectory(this,
        QStringLiteral("选择项目目录"),
        m_currentPath.isEmpty() ? QDir::homePath() : m_currentPath);

    if (!dir.isEmpty()) {
        m_pathEdit->setText(dir);
        loadDirectory(dir);
    }
}
