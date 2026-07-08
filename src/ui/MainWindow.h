#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// 本地 Key：复制 config.local.h.example → config.local.h（已 gitignore，不会上传）
#if __has_include("config.local.h")
#include "config.local.h"
#else
#define DEFAULT_API_KEY ""
#define DEFAULT_EMBEDDING_API_KEY ""
#endif

#include <QMainWindow>
#include <QSplitter>
#include <QTabWidget>
#include <QStatusBar>
#include <QPushButton>
#include <QLabel>
#include "ChatWidget.h"
#include "SessionListWidget.h"
#include "FileTreeWidget.h"
#include "SettingsDialog.h"
#include "AIService.h"
#include "DatabaseManager.h"
#include "ChatSession.h"
#include "RAGService.h"
#include "MCPServerManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    // 会话
    void onNewSession();
    void onSessionSelected(const QString& sessionId);
    void onDeleteSession(const QString& sessionId);
    void onClearSession();

    // 消息
    void onSendMessage(const QString& text);

    // AI 回复
    void onAiTextReceived(const QString& text);
    void onAiResponseFinished();
    void onAiError(const QString& error);

    // 文件
    void onFileSelected(const FileInfo& info);

    // RAG
    void onIndexProject();
    void onRagRetrievalReady(const QString& context, const QList<VectorStore::SearchResult>& results);
    void onIndexingFinished(int fileCount, int chunkCount);

    // MCP
    void onServerInitialized(const QString& name);
    void onToolResult(const QString& serverName, const QString& toolName, const QJsonObject& result);

    // 设置
    void onOpenSettings();

private:
    void setupUi();
    void setupMenuBar();
    void setupConnections();
    void loadSessions();
    void saveCurrentSession();
    void applySettings();
    void loadMCPServers();
    void saveMCPServers();

    QSplitter* m_splitter = nullptr;

    // 侧边栏
    QTabWidget* m_sidebarTabs = nullptr;
    SessionListWidget* m_sessionList = nullptr;
    FileTreeWidget* m_fileTree = nullptr;

    // 聊天区
    ChatWidget* m_chatWidget = nullptr;

    // 服务层
    AIService* m_aiService = nullptr;
    DatabaseManager* m_dbManager = nullptr;
    RAGService* m_ragService = nullptr;
    MCPServerManager* m_mcpManager = nullptr;

    // 当前会话
    ChatSession m_currentSession;
    bool m_sessionDirty = false;
    QString m_currentAiMessageId;
    QString m_accumulatedAiResponse;

    // RAG UI
    QPushButton* m_indexBtn = nullptr;
    QLabel* m_ragStatusLabel = nullptr;
    QString m_currentRAGContext;

    // MCP UI
    QLabel* m_mcpStatusLabel = nullptr;
};

#endif
