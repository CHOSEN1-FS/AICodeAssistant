#include "ChatWidget.h"
#include <QStackedWidget>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QTimer>
#include <QEvent>
#include <QFontMetrics>
#include <QResizeEvent>
#include <QTextDocument>
#include <QTextOption>

QWidget* ChatWidget::createEmptyStateWidget()
{
    auto* wrapper = new QWidget(m_scrollWrapper);
    wrapper->setStyleSheet("background: transparent;");

    auto* outerLayout = new QVBoxLayout(wrapper);
    outerLayout->setContentsMargins(24, 0, 24, 0);
    outerLayout->addStretch(1);

    auto* panel = new QWidget(wrapper);
    panel->setMaximumWidth(380);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setSpacing(12);
    panelLayout->setAlignment(Qt::AlignCenter);

    auto* iconLabel = new QLabel(QStringLiteral("✨"), panel);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setStyleSheet("font-size: 40px; background: transparent;");

    auto* titleLabel = new QLabel(QStringLiteral("AI 代码助手"), panel);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(
        "font-size: 20px; font-weight: 600; color: #6b5b4e; background: transparent;"
    );

    auto* subtitleLabel = new QLabel(QStringLiteral("已就绪，请输入问题开始对话"), panel);
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setWordWrap(true);
    subtitleLabel->setStyleSheet(
        "font-size: 13px; color: #a09080; background: transparent;"
    );

    auto* featureCard = new QWidget(panel);
    featureCard->setObjectName("emptyFeatureCard");
    auto* featureLayout = new QGridLayout(featureCard);
    featureLayout->setContentsMargins(18, 14, 18, 14);
    featureLayout->setHorizontalSpacing(20);
    featureLayout->setVerticalSpacing(10);

    auto addFeature = [&](int row, int col, const QString& emoji, const QString& text) {
        auto* label = new QLabel(QStringLiteral("%1  %2").arg(emoji, text), featureCard);
        label->setStyleSheet(
            "font-size: 13px; color: #5a5a5a; background: transparent;"
        );
        featureLayout->addWidget(label, row, col);
    };
    addFeature(0, 0, QStringLiteral("💬"), QStringLiteral("编写和解释代码"));
    addFeature(0, 1, QStringLiteral("📁"), QStringLiteral("分析项目文件"));
    addFeature(1, 0, QStringLiteral("🤖"), QStringLiteral("回答技术问题"));
    addFeature(1, 1, QStringLiteral("🔧"), QStringLiteral("调试和优化代码"));

    auto* hintLabel = new QLabel(QStringLiteral("在下方输入框输入问题，按 Enter 发送"), panel);
    hintLabel->setAlignment(Qt::AlignCenter);
    hintLabel->setStyleSheet(
        "font-size: 11px; color: #c0b0a0; background: transparent; margin-top: 4px;"
    );

    panelLayout->addWidget(iconLabel);
    panelLayout->addWidget(titleLabel);
    panelLayout->addWidget(subtitleLabel);
    panelLayout->addWidget(featureCard);
    panelLayout->addWidget(hintLabel);

    outerLayout->addWidget(panel, 0, Qt::AlignHCenter);
    outerLayout->addStretch(1);

    wrapper->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    return wrapper;
}

ChatWidget::ChatWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void ChatWidget::setupUi()
{
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);
    m_mainLayout->setSpacing(0);

    m_scrollPanel = new ChatScrollPanel(this);

    m_scrollWrapper = new QWidget(this);
    m_scrollWrapper->setStyleSheet("background-color: #f5f0eb;");
    m_scrollWrapper->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

    m_messageContainer = new QWidget(m_scrollWrapper);
    m_messageContainer->setMaximumWidth(820);
    m_messageContainer->setStyleSheet("background-color: transparent;");

    m_messageLayout = new QVBoxLayout(m_messageContainer);
    m_messageLayout->setContentsMargins(0, 8, 0, 8);
    m_messageLayout->setSpacing(12);
    m_messageLayout->addStretch();

    m_messageHost = new QWidget(m_scrollWrapper);
    m_messageHost->setStyleSheet("background: transparent;");
    auto* messageCenterLayout = new QHBoxLayout(m_messageHost);
    messageCenterLayout->setContentsMargins(0, 0, 0, 0);
    messageCenterLayout->addStretch();
    messageCenterLayout->addWidget(m_messageContainer, 1);
    messageCenterLayout->addStretch();

    m_emptyWidget = createEmptyStateWidget();

    m_contentStack = new QStackedWidget(m_scrollWrapper);
    m_contentStack->addWidget(m_messageHost);
    m_contentStack->addWidget(m_emptyWidget);

    auto* scrollOuter = new QHBoxLayout(m_scrollWrapper);
    scrollOuter->setContentsMargins(0, 0, 0, 0);
    scrollOuter->addWidget(m_contentStack, 1);

    m_scrollPanel->setContentWidget(m_scrollWrapper);
    m_mainLayout->addWidget(m_scrollPanel, 1);

    QWidget* inputArea = new QWidget(this);
    inputArea->setObjectName("chatInputArea");
    QHBoxLayout* inputAreaLayout = new QHBoxLayout(inputArea);
    inputAreaLayout->setContentsMargins(16, 10, 16, 12);

    m_inputBox = new QWidget(inputArea);
    m_inputBox->setObjectName("chatInputBox");
    auto* inputGrid = new QGridLayout(m_inputBox);
    inputGrid->setContentsMargins(6, 6, 6, 6);
    inputGrid->setSpacing(0);

    m_inputEdit = new QTextEdit(m_inputBox);
    m_inputEdit->setPlaceholderText(QStringLiteral("输入你的问题... (Shift+Enter 换行, Enter 发送)"));
    m_inputEdit->setAcceptRichText(false);
    m_inputEdit->setObjectName("chatInput");
    m_inputEdit->setFrameShape(QFrame::NoFrame);
    m_inputEdit->setLineWrapMode(QTextEdit::NoWrap);
    m_inputEdit->setWordWrapMode(QTextOption::NoWrap);
    m_inputEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_inputEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_inputEdit->document()->setDocumentMargin(4);
    m_inputEdit->installEventFilter(this);
    m_inputEdit->viewport()->installEventFilter(this);

    m_sendButton = new QPushButton(QStringLiteral("<"), m_inputBox);
    m_sendButton->setObjectName("sendBtnInline");
    m_sendButton->setToolTip(QStringLiteral("发送"));
    m_sendButton->setCursor(Qt::PointingHandCursor);
    m_sendButton->setFixedSize(kInlineSendBtnSize, kInlineSendBtnSize);
    m_sendButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    inputGrid->addWidget(m_inputEdit, 0, 0);
    inputGrid->addWidget(m_sendButton, 0, 0, Qt::AlignRight | Qt::AlignBottom);
    inputAreaLayout->addWidget(m_inputBox, 1);

    m_mainLayout->addWidget(inputArea);

    connect(m_inputEdit, &QTextEdit::textChanged, this, &ChatWidget::adjustInputHeight);
    connect(m_sendButton, &QPushButton::clicked, this, &ChatWidget::submitMessage);
    showEmptyState();
    adjustInputHeight();
}

void ChatWidget::showEmptyState()
{
    if (m_contentStack && m_emptyWidget) {
        m_contentStack->setCurrentWidget(m_emptyWidget);
    }
}

void ChatWidget::hideEmptyState()
{
    if (m_contentStack && m_messageHost) {
        m_contentStack->setCurrentWidget(m_messageHost);
    }
}

void ChatWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    adjustInputHeight();
}

void ChatWidget::submitMessage()
{
    const QString text = m_inputEdit->toPlainText().trimmed();
    if (!text.isEmpty()) {
        emit sendMessageClicked(text);
    }
}

void ChatWidget::loadSession(const ChatSession& session)
{
    m_currentSession = session;
    clearMessages();

    for (const auto& msg : session.messages()) {
        addBubble(msg);
    }
}

void ChatWidget::clearMessages()
{
    while (m_messageLayout->count() > 0) {
        QLayoutItem* item = m_messageLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_messageLayout->addStretch();
    m_streamingBubble = nullptr;
    showEmptyState();
}

void ChatWidget::addUserBubble(const QString& sessionId, const QString& content)
{
    hideEmptyState();

    Message userMsg(sessionId, Message::User, content);
    ChatBubble* bubble = new ChatBubble(userMsg, m_messageContainer);
    m_messageLayout->insertWidget(m_messageLayout->count() - 1, bubble);

    QTimer::singleShot(50, this, [this]() {
        if (m_scrollPanel) {
            m_scrollPanel->scrollToBottom();
        }
    });
}

void ChatWidget::addBubble(const Message& message)
{
    hideEmptyState();

    ChatBubble* bubble = new ChatBubble(message, m_messageContainer);
    m_messageLayout->insertWidget(m_messageLayout->count() - 1, bubble);

    QTimer::singleShot(50, this, [this]() {
        if (m_scrollPanel) {
            m_scrollPanel->scrollToBottom();
        }
    });
}

void ChatWidget::startStreamingMessage(const QString& messageId)
{
    hideEmptyState();
    m_streamingMessageId = messageId;

    Message msg(m_currentSession.id(), Message::Assistant, "");
    msg.id = messageId;
    msg.isStreaming = true;

    m_streamingBubble = new ChatBubble(msg, m_messageContainer);
    m_messageLayout->insertWidget(m_messageLayout->count() - 1, m_streamingBubble);

    QTimer::singleShot(50, this, [this]() {
        if (m_scrollPanel) {
            m_scrollPanel->scrollToBottom();
        }
    });
}

void ChatWidget::appendStreamText(const QString& text)
{
    if (m_streamingBubble) {
        m_streamingBubble->updateContent(text);

        if (m_scrollPanel) {
            m_scrollPanel->scrollToBottom();
        }
    }
}

void ChatWidget::finishStreaming()
{
    if (m_streamingBubble) {
        m_streamingBubble->setStreamingFinished();
        m_streamingBubble = nullptr;
    }
}

QString ChatWidget::inputText() const
{
    return m_inputEdit->toPlainText().trimmed();
}

void ChatWidget::clearInput()
{
    m_inputEdit->clear();
    adjustInputHeight();
}

void ChatWidget::adjustInputHeight()
{
    if (!m_inputEdit || !m_inputBox)
        return;

    QTextDocument* doc = m_inputEdit->document();
    doc->setTextWidth(-1);

    QFontMetrics fm(m_inputEdit->font());
    const int lineHeight = fm.lineSpacing();
    const int docMargin = static_cast<int>(doc->documentMargin());

    int blockCount = doc->blockCount();
    if (blockCount < 1)
        blockCount = 1;

    const int contentHeight = blockCount * lineHeight + docMargin * 2;
    const int verticalPadding = 20;
    int height = qBound(
        kInputMinHeight,
        contentHeight + verticalPadding,
        kInputMaxHeight);

    m_inputBox->setFixedHeight(height);
    m_inputEdit->setFixedHeight(height - 12);

    m_inputEdit->setVerticalScrollBarPolicy(
        contentHeight + verticalPadding > kInputMaxHeight
            ? Qt::ScrollBarAsNeeded
            : Qt::ScrollBarAlwaysOff);
}

bool ChatWidget::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_inputEdit->viewport() && event->type() == QEvent::Resize) {
        QTimer::singleShot(0, this, &ChatWidget::adjustInputHeight);
    }

    if (obj == m_inputEdit) {
        if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
            m_inputBox->setProperty("focused", event->type() == QEvent::FocusIn);
            m_inputBox->update();
        } else if (event->type() == QEvent::KeyPress) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
                if (keyEvent->modifiers() & Qt::ShiftModifier) {
                    m_inputEdit->insertPlainText("\n");
                    adjustInputHeight();
                    return true;
                }
                submitMessage();
                return true;
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}
