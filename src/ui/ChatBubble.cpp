#include "ChatBubble.h"
#include "CodeHighlighter.h"
#include <QTimer>
#include <QFont>
#include <QTextCursor>

ChatBubble::ChatBubble(const Message& message, QWidget* parent)
    : QWidget(parent)
    , m_message(message)
    , m_isStreaming(message.isStreaming)
{
    setupUi();
    rebuildContent();
}

void ChatBubble::updateContent(const QString& newText)
{
    m_message.content += newText;
    m_isStreaming = true;
    rebuildContent();
}

void ChatBubble::setStreamingFinished()
{
    m_isStreaming = false;
    m_message.isStreaming = false;
    rebuildContent();
}

void ChatBubble::setupUi()
{
    const bool isUser = (m_message.role == Message::User);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 4, 0, 4);
    mainLayout->setSpacing(0);

    m_bubbleCard = new QWidget(this);
    m_bubbleCard->setObjectName(isUser ? QStringLiteral("userBubbleCard")
                                       : QStringLiteral("assistantBubbleCard"));
    m_bubbleCard->setAttribute(Qt::WA_StyledBackground, true);
    if (isUser) {
        m_bubbleCard->setStyleSheet(
            "QWidget#userBubbleCard {"
            "  background-color: #e3f0ff;"
            "  border: none;"
            "  border-radius: 12px;"
            "}"
        );
    } else {
        m_bubbleCard->setStyleSheet(
            "QWidget#assistantBubbleCard {"
            "  background-color: #fff9eb;"
            "  border: none;"
            "  border-radius: 12px;"
            "}"
        );
    }

    QVBoxLayout* cardLayout = new QVBoxLayout(m_bubbleCard);
    cardLayout->setContentsMargins(14, 10, 14, 12);
    cardLayout->setSpacing(6);

    QHBoxLayout* headerLayout = new QHBoxLayout;
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(8);

    if (isUser) {
        m_roleLabel = new QLabel(QStringLiteral("你"), m_bubbleCard);
        m_roleLabel->setStyleSheet(
            "font-size: 13px; font-weight: 600; color: #2563eb; background: transparent;"
        );
    } else {
        m_roleLabel = new QLabel(QStringLiteral("AI 代码助手"), m_bubbleCard);
        m_roleLabel->setStyleSheet(
            "font-size: 13px; font-weight: 600; color: #b45309; background: transparent;"
        );
    }

    m_timeLabel = new QLabel(m_message.timestamp.toString("HH:mm"), m_bubbleCard);
    m_timeLabel->setStyleSheet(
        "font-size: 11px; color: #a09080; background: transparent;"
    );

    headerLayout->addWidget(m_roleLabel);
    headerLayout->addWidget(m_timeLabel);
    headerLayout->addStretch();
    cardLayout->addLayout(headerLayout);

    m_contentContainer = new QWidget(m_bubbleCard);
    m_contentContainer->setStyleSheet("background: transparent;");
    m_contentLayout = new QVBoxLayout(m_contentContainer);
    m_contentLayout->setContentsMargins(0, 0, 0, 0);
    m_contentLayout->setSpacing(8);
    cardLayout->addWidget(m_contentContainer);

    mainLayout->addWidget(m_bubbleCard);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
}

void ChatBubble::clearContent()
{
    m_documentViews.clear();
    while (QLayoutItem* item = m_contentLayout->takeAt(0)) {
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
}

void ChatBubble::rebuildContent()
{
    m_timeLabel->setText(m_message.timestamp.toString("HH:mm"));
    clearContent();

    if (m_message.role == Message::User) {
        QLabel* label = new QLabel(m_message.content, m_contentContainer);
        label->setWordWrap(true);
        label->setFocusPolicy(Qt::ClickFocus);
        label->setTextInteractionFlags(
            Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
        label->setStyleSheet(
            "QLabel {"
            "  font-size: 14px; line-height: 1.7; color: #4a4a4a;"
            "  background: transparent; padding: 0;"
            "}"
        );
        m_contentLayout->addWidget(label);
        return;
    }

    const QList<MarkdownSegment> segments = m_renderer.parseSegments(m_message.content);
    if (segments.isEmpty() && m_message.content.isEmpty()) {
        return;
    }

    for (const MarkdownSegment& seg : segments) {
        if (seg.type == MarkdownSegment::Code) {
            m_contentLayout->addWidget(createCodeBlockWidget(seg.content, seg.language));
        } else {
            m_contentLayout->addWidget(createTextBlockWidget(seg.content));
        }
    }

    if (m_isStreaming) {
        QLabel* cursor = new QLabel(QStringLiteral("▍"), m_contentContainer);
        cursor->setStyleSheet("color: #6b8b6b; font-size: 14px; background: transparent;");
        m_contentLayout->addWidget(cursor);
    }

    scheduleHeightAdjust();
}

DocumentViewWidget* ChatBubble::createTextBlockWidget(const QString& markdown)
{
    auto* view = new DocumentViewWidget(DocumentViewWidget::WidgetWidth, m_contentContainer);
    view->setObjectName(QStringLiteral("chatContentBrowser"));
    view->setDefaultStyleSheet(m_renderer.defaultStyleSheet());
    view->setHtml(m_renderer.toHtml(markdown));
    m_documentViews.append(view);
    return view;
}

QWidget* ChatBubble::createCodeBlockWidget(const QString& code, const QString& language)
{
    auto* wrapper = new QWidget(m_contentContainer);
    wrapper->setStyleSheet("background: transparent;");

    auto* layout = new QVBoxLayout(wrapper);
    layout->setContentsMargins(0, 4, 0, 4);
    layout->setSpacing(0);

    QString langLabel = language.isEmpty() ? QStringLiteral("code") : language;
    auto* langBar = new QLabel(langLabel, wrapper);
    langBar->setStyleSheet(
        "QLabel {"
        "  background-color: #e8e4df; color: #8a7a6a;"
        "  font-size: 11px; padding: 5px 12px;"
        "  border: 1px solid #d8d0c8; border-bottom: none;"
        "  border-top-left-radius: 8px; border-top-right-radius: 8px;"
        "}"
    );
    layout->addWidget(langBar);

    auto* view = new DocumentViewWidget(DocumentViewWidget::NoWrap, wrapper);
    view->setObjectName(QStringLiteral("chatCodeBlock"));
    view->setDocumentMargin(12);
    view->setPlainText(code);
    view->setFont(QFont(QStringLiteral("Consolas"), 13));
    if (view->font().family() != QStringLiteral("Consolas")) {
        view->setFont(QFont(QStringLiteral("Courier New"), 13));
    }

    QTextCursor baseCursor(view->document());
    baseCursor.select(QTextCursor::Document);
    QTextCharFormat baseFormat;
    baseFormat.setForeground(QColor("#24292e"));
    baseFormat.setFont(view->font());
    baseCursor.mergeCharFormat(baseFormat);

    auto* highlighter = new CodeHighlighter(view->document());
    highlighter->setLanguage(CodeHighlighter::detectLanguage(language));
    highlighter->rehighlight();

    layout->addWidget(view);
    m_documentViews.append(view);

    return wrapper;
}

void ChatBubble::adjustContentHeights()
{
    for (DocumentViewWidget* view : m_documentViews) {
        if (view)
            view->updateDocumentHeight();
    }

    updateGeometry();
    if (parentWidget())
        parentWidget()->updateGeometry();
}

void ChatBubble::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    scheduleHeightAdjust();
}

void ChatBubble::scheduleHeightAdjust()
{
    adjustContentHeights();
    QTimer::singleShot(50, this, &ChatBubble::adjustContentHeights);
    QTimer::singleShot(150, this, &ChatBubble::adjustContentHeights);
}
