#ifndef CHATWIDGET_H
#define CHATWIDGET_H

#include <QWidget>
#include <QVBoxLayout>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QList>
#include "ChatBubble.h"
#include "ChatSession.h"
#include "ChatScrollPanel.h"

class QStackedWidget;

class ChatWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChatWidget(QWidget* parent = nullptr);

    void loadSession(const ChatSession& session);
    void addUserBubble(const QString& sessionId, const QString& content);
    void clearMessages();
    void startStreamingMessage(const QString& messageId);
    void appendStreamText(const QString& text);
    void finishStreaming();
    QString inputText() const;
    void clearInput();

protected:
    void resizeEvent(QResizeEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;

signals:
    void sendMessageClicked(const QString& text);
    void clearSessionRequested();

private:
    void setupUi();
    void addBubble(const Message& message);
    void adjustInputHeight();
    void submitMessage();
    void showEmptyState();
    void hideEmptyState();
    QWidget* createEmptyStateWidget();

    static constexpr int kInputMinHeight = 40;
    static constexpr int kInputMaxHeight = 180;
    static constexpr int kInlineSendBtnSize = 32;

    QVBoxLayout* m_mainLayout = nullptr;
    ChatScrollPanel* m_scrollPanel = nullptr;
    QWidget* m_scrollWrapper = nullptr;
    QWidget* m_messageContainer = nullptr;
    QVBoxLayout* m_messageLayout = nullptr;
    QTextEdit* m_inputEdit = nullptr;
    QPushButton* m_sendButton = nullptr;
    QWidget* m_inputBox = nullptr;
    ChatSession m_currentSession;
    ChatBubble* m_streamingBubble = nullptr;
    QString m_streamingMessageId;
    QWidget* m_emptyWidget = nullptr;
    QWidget* m_messageHost = nullptr;
    QStackedWidget* m_contentStack = nullptr;
};

#endif // CHATWIDGET_H
