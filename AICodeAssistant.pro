QT += core gui widgets network sql

CONFIG += c++17
CONFIG += sdk_no_version_check

TARGET = AICodeAssistant
TEMPLATE = app

SOURCES += \
    src/main.cpp \
    src/core/Message.cpp \
    src/core/ChatSession.cpp \
    src/core/AIService.cpp \
    src/core/SSEClient.cpp \
    src/core/DatabaseManager.cpp \
    src/core/FileIndexer.cpp \
    src/core/CodeSplitter.cpp \
    src/core/EmbeddingClient.cpp \
    src/core/VectorStore.cpp \
    src/core/RAGService.cpp \
    src/core/MCPClient.cpp \
    src/core/MCPServerManager.cpp \
    src/ui/MainWindow.cpp \
    src/ui/ChatWidget.cpp \
    src/ui/ChatScrollPanel.cpp \
    src/ui/ChatBubble.cpp \
    src/ui/DocumentViewWidget.cpp \
    src/ui/SessionListWidget.cpp \
    src/ui/FileTreeWidget.cpp \
    src/ui/MarkdownRenderer.cpp \
    src/ui/CodeHighlighter.cpp \
    src/ui/SettingsDialog.cpp \
    src/utils/ThemeManager.cpp

HEADERS += \
    src/core/Message.h \
    src/core/ChatSession.h \
    src/core/AIService.h \
    src/core/SSEClient.h \
    src/core/DatabaseManager.h \
    src/core/FileIndexer.h \
    src/core/CodeSplitter.h \
    src/core/EmbeddingClient.h \
    src/core/VectorStore.h \
    src/core/RAGService.h \
    src/core/MCPClient.h \
    src/core/MCPServerManager.h \
    src/ui/MainWindow.h \
    src/ui/ChatWidget.h \
    src/ui/ChatScrollPanel.h \
    src/ui/ChatBubble.h \
    src/ui/DocumentViewWidget.h \
    src/ui/SessionListWidget.h \
    src/ui/FileTreeWidget.h \
    src/ui/MarkdownRenderer.h \
    src/ui/CodeHighlighter.h \
    src/ui/SettingsDialog.h \
    src/utils/ThemeManager.h

RESOURCES += \
    resources/resources.qrc

INCLUDEPATH += src src/core src/ui src/utils
