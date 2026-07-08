#include "MainWindow.h"
#include "ThemeManager.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QApplication>
#include <QDir>
#include <QTimer>
#include <QUuid>
#include <QFile>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_aiService(new AIService(this))
    , m_dbManager(new DatabaseManager(this))
    , m_ragService(new RAGService(this))
    , m_mcpManager(new MCPServerManager(this))
{
    setupUi();
    setupMenuBar();
    setupConnections();

    // 初始化数据库
    if (!m_dbManager->initialize()) {
        QMessageBox::warning(this, "数据库错误",
            "无法初始化数据库，历史记录功能可能不可用");
    }

    // 加载设置
    applySettings();

    // 加载已有会话
    loadSessions();
    if (m_currentSession.id().isEmpty())
        onNewSession();

    // 加载 MCP 配置
    loadMCPServers();

    statusBar()->showMessage("就绪", 3000);
}

MainWindow::~MainWindow()
{
    saveCurrentSession();
    m_mcpManager->stopAll();
}

void MainWindow::setupUi()
{
    setWindowTitle("AI 代码助手");
    setMinimumSize(960, 640);
    resize(1200, 800);

    m_splitter = new QSplitter(Qt::Horizontal, this);
    m_splitter->setHandleWidth(1);
    setCentralWidget(m_splitter);

    // ====== 左侧侧边栏 ======
    QWidget* sidebarWidget = new QWidget(this);
    sidebarWidget->setMinimumWidth(180);
    sidebarWidget->setMaximumWidth(320);
    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebarWidget);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(0);

    m_sidebarTabs = new QTabWidget(this);
    // 内部控件不再设 min/max width，由外层 sidebarWidget 统一控制

    m_sessionList = new SessionListWidget(this);
    m_fileTree = new FileTreeWidget(this);
    m_sidebarTabs->addTab(m_sessionList, "对话");
    m_sidebarTabs->addTab(m_fileTree, "文件");

    sidebarLayout->addWidget(m_sidebarTabs, 1);

    // ====== RAG 状态区域 ======
    QWidget* ragWidget = new QWidget(this);
    QHBoxLayout* ragLayout = new QHBoxLayout(ragWidget);
    ragLayout->setContentsMargins(8, 4, 8, 4);
    m_indexBtn = new QPushButton("索引项目", this);
    m_indexBtn->setObjectName("secondaryBtn");
    m_ragStatusLabel = new QLabel("RAG 未就绪", this);
    m_ragStatusLabel->setStyleSheet("font-size: 11px; color: #c0b0a0; background: transparent;");
    m_ragStatusLabel->setWordWrap(true);
    ragLayout->addWidget(m_indexBtn);
    ragLayout->addWidget(m_ragStatusLabel, 1);
    sidebarLayout->addWidget(ragWidget);

    m_splitter->addWidget(sidebarWidget);

    // ====== 中心聊天区域 ======
    m_chatWidget = new ChatWidget(this);
    m_splitter->addWidget(m_chatWidget);

    m_splitter->setStretchFactor(0, 0);
    m_splitter->setStretchFactor(1, 1);
    m_splitter->setSizes({220, 980});
}

void MainWindow::setupMenuBar()
{
    QMenu* fileMenu = menuBar()->addMenu("文件(&F)");
    fileMenu->addAction("新对话(&N)", this, &MainWindow::onNewSession, QKeySequence::New);
    fileMenu->addSeparator();
    fileMenu->addAction("退出(&Q)", qApp, &QApplication::quit, QKeySequence::Quit);

    QMenu* toolMenu = menuBar()->addMenu("工具(&T)");
    toolMenu->addAction("设置(&S)...", this, &MainWindow::onOpenSettings, QKeySequence::Preferences);

    QMenu* helpMenu = menuBar()->addMenu("帮助(&H)");
    helpMenu->addAction("关于(&A)", this, [this]() {
        QMessageBox::about(this, "关于 AI 代码助手",
            "AI 代码助手 v2.0\n\n"
            "基于 Qt 6 + C++17 开发。\n"
            "集成 RAG 本地代码检索 + MCP 工具协议。\n"
            "技术栈: Qt 6 / C++17 / SQLite / DeepSeek API / MCP");
    });
}

void MainWindow::setupConnections()
{
    // 会话
    connect(m_sessionList, &SessionListWidget::newSessionRequested,
            this, &MainWindow::onNewSession);
    connect(m_sessionList, &SessionListWidget::sessionSelected,
            this, &MainWindow::onSessionSelected);
    connect(m_sessionList, &SessionListWidget::deleteSessionRequested,
            this, &MainWindow::onDeleteSession);

    // 消息
    connect(m_chatWidget, &ChatWidget::sendMessageClicked,
            this, &MainWindow::onSendMessage);
    connect(m_chatWidget, &ChatWidget::clearSessionRequested,
            this, &MainWindow::onClearSession);

    // AI 回复
    connect(m_aiService, &AIService::textReceived,
            this, &MainWindow::onAiTextReceived);
    connect(m_aiService, &AIService::responseFinished,
            this, &MainWindow::onAiResponseFinished);
    connect(m_aiService, &AIService::errorOccurred,
            this, &MainWindow::onAiError);

    // 文件
    connect(m_fileTree, &FileTreeWidget::fileSelected,
            this, &MainWindow::onFileSelected);

    // RAG
    connect(m_indexBtn, &QPushButton::clicked, this, &MainWindow::onIndexProject);
    connect(m_ragService, &RAGService::indexingFinished,
            this, &MainWindow::onIndexingFinished);
    connect(m_ragService, &RAGService::retrievalReady,
            this, &MainWindow::onRagRetrievalReady);
    connect(m_ragService, &RAGService::indexingProgress,
            this, [this](int cur, int total) {
        m_ragStatusLabel->setText(QString("索引中: %1/%2").arg(cur).arg(total));
    });
    connect(m_ragService, &RAGService::errorOccurred,
            this, [this](const QString& err) {
        m_ragStatusLabel->setText("RAG 错误: " + err);
    });

    // MCP
    connect(m_mcpManager, &MCPServerManager::serverInitialized,
            this, &MainWindow::onServerInitialized);
    connect(m_mcpManager, &MCPServerManager::toolResult,
            this, &MainWindow::onToolResult);
}

void MainWindow::loadSessions()
{
    QList<ChatSession> sessions = m_dbManager->loadAllSessions();
    m_sessionList->loadSessions(sessions);
    if (!sessions.isEmpty()) {
        m_currentSession = sessions.first();
        m_chatWidget->loadSession(m_currentSession);
        m_sessionList->selectSession(m_currentSession.id());
        m_sessionDirty = false;
    }
}

void MainWindow::saveCurrentSession()
{
    if (m_sessionDirty && !m_currentSession.id().isEmpty()) {
        m_dbManager->saveSession(m_currentSession);
        m_sessionDirty = false;
    }
}

void MainWindow::applySettings()
{
    QString apiKey = m_dbManager->loadSetting("api_key");
    QString model = m_dbManager->loadSetting("model", "deepseek-chat");
    QString embedKey = m_dbManager->loadSetting("embedding_api_key");

    // 默认值
    if (apiKey.isEmpty()) apiKey = DEFAULT_API_KEY;
    if (embedKey.isEmpty()) embedKey = DEFAULT_EMBEDDING_API_KEY;

    if (!apiKey.isEmpty())
        m_aiService->setApiKey(apiKey);
    m_aiService->setModel(model);

    // Embedding 专用 Key（SiliconFlow 免费 Key，和 DeepSeek 不同）
    if (!embedKey.isEmpty())
        m_ragService->setApiKey(embedKey);
}

void MainWindow::loadMCPServers()
{
    QString json = m_dbManager->loadSetting("mcp_servers");
    if (!json.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8());
        if (doc.isArray())
            m_mcpManager->configsFromJson(doc.array());
    }
    m_mcpManager->startAutoStartServers();

    if (!m_mcpManager->initializedServers().isEmpty())
        statusBar()->showMessage("MCP 服务器已连接", 2000);
}

void MainWindow::saveMCPServers()
{
    QJsonArray arr = m_mcpManager->configsToJson();
    QString json = QJsonDocument(arr).toJson(QJsonDocument::Compact);
    m_dbManager->saveSetting("mcp_servers", json);
}

// ====== 会话操作 ======

void MainWindow::onNewSession()
{
    saveCurrentSession();
    m_currentSession = ChatSession();
    m_chatWidget->loadSession(m_currentSession);
    m_sessionList->addSession(m_currentSession);
    m_sessionList->selectSession(m_currentSession.id());
    m_sessionDirty = true;
}

void MainWindow::onSessionSelected(const QString& sessionId)
{
    saveCurrentSession();
    m_currentSession = m_dbManager->loadSession(sessionId);
    m_chatWidget->loadSession(m_currentSession);
    m_sessionDirty = false;
}

void MainWindow::onDeleteSession(const QString& sessionId)
{
    QMessageBox::StandardButton reply = QMessageBox::question(this,
        "确认删除", "确定要删除这个对话吗？",
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        m_dbManager->deleteSession(sessionId);
        m_sessionList->removeSession(sessionId);
        if (m_currentSession.id() == sessionId) {
            m_currentSession = ChatSession();
            m_chatWidget->clearMessages();
            m_sessionDirty = false;
            QList<ChatSession> sessions = m_dbManager->loadAllSessions();
            if (!sessions.isEmpty()) {
                m_currentSession = sessions.first();
                m_chatWidget->loadSession(m_currentSession);
                m_sessionList->selectSession(m_currentSession.id());
            } else {
                onNewSession();
            }
        }
    }
}

void MainWindow::onClearSession()
{
    if (m_currentSession.isEmpty()) return;

    if (QMessageBox::question(this, "确认清空",
            "确定要清空当前对话的所有消息吗？",
            QMessageBox::Yes | QMessageBox::No) == QMessageBox::Yes) {
        m_currentSession.clearMessages();
        m_dbManager->deleteMessages(m_currentSession.id());
        m_chatWidget->clearMessages();
        m_sessionDirty = true;
    }
}

// ====== 消息 ======

void MainWindow::onSendMessage(const QString& text)
{
    if (text.isEmpty() || m_aiService->isBusy()) return;

    // 创建用户消息
    Message userMsg(m_currentSession.id(), Message::User, text);
    m_currentSession.addMessage(userMsg);
    m_chatWidget->addUserBubble(m_currentSession.id(), text);
    m_chatWidget->clearInput();

    m_currentAiMessageId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_accumulatedAiResponse.clear();
    m_chatWidget->startStreamingMessage(m_currentAiMessageId);

    // ★ RAG: 先检索，再发送
    if (m_ragService->isReady()) {
        m_currentRAGContext.clear();
        // 异步检索
        m_ragService->retrieveContext(text);
        // 检索完成后（onRagRetrievalReady）会触发 AI 请求
    } else {
        // 没有 RAG，直接发送
        m_aiService->sendMessage(m_currentSession.messages());
    }

    m_sessionDirty = true;
    statusBar()->showMessage("AI 正在回复...");
}

void MainWindow::onRagRetrievalReady(const QString& context,
                                       const QList<VectorStore::SearchResult>& results)
{
    m_currentRAGContext = context;

    if (!context.isEmpty()) {
        qDebug() << "RAG retrieved" << results.size() << "results";
        // 将检索结果注入到 AI 请求中
        m_aiService->sendMessage(m_currentSession.messages(), context);
    } else {
        // 没有检索结果，普通发送
        m_aiService->sendMessage(m_currentSession.messages());
    }
}

// ====== AI 回复 ======

void MainWindow::onAiTextReceived(const QString& text)
{
    m_accumulatedAiResponse += text;
    m_chatWidget->appendStreamText(text);
}

void MainWindow::onAiResponseFinished()
{
    m_chatWidget->finishStreaming();

    if (!m_currentAiMessageId.isEmpty()) {
        Message aiMsg(m_currentSession.id(), Message::Assistant, m_accumulatedAiResponse);
        aiMsg.id = m_currentAiMessageId;
        m_currentSession.addMessage(aiMsg);
        m_sessionDirty = true;
    }

    // ★ 解析工具调用（MCP）
    // 如果 AI 回复中包含工具调用指令，这里解析并执行
    if (m_accumulatedAiResponse.contains("<tool_call>")) {
        QStringList lines = m_accumulatedAiResponse.split('\n');
        for (const QString& line : lines) {
            if (line.contains("<tool_call>")) {
                QString jsonStr = line;
                jsonStr.remove("<tool_call>").remove("</tool_call>").trimmed();
                QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8());
                if (doc.isObject()) {
                    QJsonObject obj = doc.object();
                    QString toolName = obj["name"].toString();
                    QJsonObject args = obj["arguments"].toObject();
                    QString server = obj["server"].toString();

                    if (!server.isEmpty() && m_mcpManager->hasClient(server)) {
                        m_mcpManager->client(server)->callTool(toolName, args);
                    } else if (!m_mcpManager->initializedServers().isEmpty()) {
                        // 用第一个初始化的服务器
                        QString firstServer = m_mcpManager->initializedServers().first();
                        m_mcpManager->client(firstServer)->callTool(toolName, args);
                    }
                }
            }
        }
    }

    saveCurrentSession();
    m_sessionList->updateSession(m_currentSession);
    statusBar()->showMessage("回复完成", 3000);
}

void MainWindow::onAiError(const QString& error)
{
    m_chatWidget->finishStreaming();
    QMessageBox::warning(this, "AI 回复出错", error);
    statusBar()->showMessage("错误: " + error);
}

// ====== 文件 ======

void MainWindow::onFileSelected(const FileInfo& info)
{
    QString fileMsg = QString("请分析这个文件:\n路径: %1\n\n").arg(info.filePath);

    QFile file(info.filePath);
    if (file.exists() && file.size() < 100 * 1024) {
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QString content = QString::fromUtf8(file.readAll());
            file.close();
            if (content.length() > 3000)
                content = content.left(3000) + "\n... [文件过长，已截断]";
            fileMsg += QString("```%1\n%2\n```").arg(info.language.toLower()).arg(content);
        }
    }
    onSendMessage(fileMsg);
}

// ====== RAG ======

void MainWindow::onIndexProject()
{
    // 从文件树的路径输入框获取目标目录
    QString dir = m_fileTree->currentDirectory();
    if (dir.isEmpty()) {
        statusBar()->showMessage("请先在文件标签页中输入项目目录", 3000);
        return;
    }

    // 确保是有效目录
    QFileInfo fi(dir);
    if (!fi.exists() || !fi.isDir()) {
        statusBar()->showMessage("目录无效: " + dir, 3000);
        return;
    }

    m_ragStatusLabel->setText("正在索引...");
    m_indexBtn->setEnabled(false);
    m_ragService->indexProject(dir);
}

void MainWindow::onIndexingFinished(int fileCount, int chunkCount)
{
    m_indexBtn->setEnabled(true);
    if (chunkCount > 0) {
        m_ragStatusLabel->setText(
            QString("RAG 就绪: %1 文件, %2 代码块").arg(fileCount).arg(chunkCount));
        statusBar()->showMessage(
            QString("RAG 索引完成: %1 文件, %2 代码块").arg(fileCount).arg(chunkCount), 5000);
    } else {
        m_ragStatusLabel->setText("RAG 未就绪（无索引文件）");
    }
}

// ====== MCP ======

void MainWindow::onServerInitialized(const QString& name)
{
    statusBar()->showMessage("MCP 服务器已连接: " + name, 3000);
}

void MainWindow::onToolResult(const QString& serverName, const QString& toolName, const QJsonObject& result)
{
    Q_UNUSED(serverName)
    Q_UNUSED(toolName)
    // 工具调用结果可以通过新的气泡展示，或注入到对话中
    QString resultText = QJsonDocument(result).toJson(QJsonDocument::Indented);
    qDebug() << "MCP tool result:" << resultText;
    // 简化处理：在状态栏显示
    statusBar()->showMessage("MCP 工具调用完成", 2000);
}

// ====== 设置 ======

void MainWindow::onOpenSettings()
{
    SettingsDialog dialog(this);
    dialog.setApiKey(m_aiService->apiKey());
    dialog.setModel(m_aiService->model());
    dialog.setEmbeddingApiKey(m_dbManager->loadSetting("embedding_api_key"));

    if (dialog.exec() == QDialog::Accepted) {
        m_dbManager->saveSetting("api_key", dialog.apiKey());
        m_dbManager->saveSetting("model", dialog.model());
        m_dbManager->saveSetting("embedding_api_key", dialog.embeddingApiKey());

        m_aiService->setApiKey(dialog.apiKey());
        m_aiService->setModel(dialog.model());
        m_ragService->setApiKey(dialog.embeddingApiKey());
        statusBar()->showMessage("设置已保存", 2000);
    }
}
