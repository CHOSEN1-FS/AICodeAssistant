#include "ChatScrollPanel.h"
#include <QWheelEvent>
#include <QTimer>

ChatScrollPanel::ChatScrollPanel(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("chatScrollPanel"));
    setStyleSheet(QStringLiteral("background-color: #f5f0eb;"));
}

void ChatScrollPanel::setContentWidget(QWidget* widget)
{
    if (m_content) {
        m_content->removeEventFilter(this);
    }

    m_content = widget;
    if (!m_content) {
        return;
    }

    m_content->setParent(this);
    m_content->move(0, 0);
    m_content->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    m_content->installEventFilter(this);
    m_content->show();
    updateScrollLimits();
}

void ChatScrollPanel::scrollToBottom()
{
    updateScrollLimits();
    m_scrollOffset = m_maxScroll;
    applyScrollOffset();
}

void ChatScrollPanel::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    if (m_content) {
        m_content->setFixedWidth(width());
    }
    updateScrollLimits();
}

void ChatScrollPanel::wheelEvent(QWheelEvent* event)
{
    if (!m_content || m_maxScroll <= 0) {
        event->ignore();
        return;
    }

    m_scrollOffset -= event->angleDelta().y();
    updateScrollLimits();
    event->accept();
}

bool ChatScrollPanel::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_content
        && (event->type() == QEvent::Resize
            || event->type() == QEvent::LayoutRequest
            || event->type() == QEvent::Show)) {
        QTimer::singleShot(0, this, [this]() { updateScrollLimits(); });
    }
    return QWidget::eventFilter(watched, event);
}

void ChatScrollPanel::updateScrollLimits()
{
    if (!m_content) {
        m_maxScroll = 0;
        m_scrollOffset = 0;
        return;
    }

    m_content->setFixedWidth(qMax(width(), 1));
    m_content->adjustSize();

    const int contentHeight = m_content->height();
    const int viewHeight = height();
    m_maxScroll = qMax(0, contentHeight - viewHeight);

    const bool stickToBottom = (m_scrollOffset >= m_maxScroll - 8);
    if (stickToBottom) {
        m_scrollOffset = m_maxScroll;
    } else {
        m_scrollOffset = qBound(0, m_scrollOffset, m_maxScroll);
    }

    applyScrollOffset();
}

void ChatScrollPanel::applyScrollOffset()
{
    if (m_content) {
        m_content->move(0, -m_scrollOffset);
    }
}
