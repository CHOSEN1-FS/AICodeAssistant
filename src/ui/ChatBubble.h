#ifndef CHATBUBBLE_H
#define CHATBUBBLE_H

#include <QWidget>
#include <QLabel>
#include <QDateTime>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QResizeEvent>
#include "Message.h"
#include "MarkdownRenderer.h"
#include "DocumentViewWidget.h"

class ChatBubble : public QWidget {
    Q_OBJECT
public:
    explicit ChatBubble(const Message& message, QWidget* parent = nullptr);

    const Message& message() const { return m_message; }

    void updateContent(const QString& newText);
    void setStreamingFinished();

signals:
    void codeBlockClicked(const QString& code, const QString& language);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupUi();
    void rebuildContent();
    void clearContent();
    void adjustContentHeights();
    void scheduleHeightAdjust();
    QWidget* createCodeBlockWidget(const QString& code, const QString& language);
    DocumentViewWidget* createTextBlockWidget(const QString& markdown);

    Message m_message;
    MarkdownRenderer m_renderer;
    bool m_isStreaming = false;

    QLabel* m_roleLabel = nullptr;
    QLabel* m_timeLabel = nullptr;
    QWidget* m_bubbleCard = nullptr;
    QWidget* m_contentContainer = nullptr;
    QVBoxLayout* m_contentLayout = nullptr;
    QList<DocumentViewWidget*> m_documentViews;
};

#endif // CHATBUBBLE_H
