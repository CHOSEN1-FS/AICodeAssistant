#include "SessionListWidget.h"
#include <QLabel>
#include <QMenu>
#include <QFontMetrics>
#include <QResizeEvent>

namespace {
constexpr int kSessionItemHeight = 28;
}

SessionListWidget::SessionListWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void SessionListWidget::setupUi()
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(4);

    QLabel* title = new QLabel(QStringLiteral("对话历史"), this);
    title->setStyleSheet(
        "font-size: 12px; font-weight: 600; color: #8a7a6a; "
        "padding: 0 2px; background: transparent;"
    );
    layout->addWidget(title);

    m_newSessionBtn = new QPushButton(QStringLiteral("＋ 新对话"), this);
    m_newSessionBtn->setObjectName("newSessionBtn");
    m_newSessionBtn->setCursor(Qt::PointingHandCursor);
    m_newSessionBtn->setFixedHeight(28);
    layout->addWidget(m_newSessionBtn);

    m_listWidget = new QListWidget(this);
    m_listWidget->setObjectName("sessionList");
    m_listWidget->setFrameShape(QFrame::NoFrame);
    m_listWidget->setWordWrap(false);
    m_listWidget->setTextElideMode(Qt::ElideRight);
    m_listWidget->setUniformItemSizes(true);
    m_listWidget->setSpacing(1);
    m_listWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    layout->addWidget(m_listWidget, 1);

    connect(m_newSessionBtn, &QPushButton::clicked,
            this, &SessionListWidget::newSessionRequested);
    connect(m_listWidget, &QListWidget::itemClicked,
            this, &SessionListWidget::onItemClicked);

    connect(m_listWidget, &QWidget::customContextMenuRequested,
            this, [this](const QPoint& pos) {
        QListWidgetItem* item = m_listWidget->itemAt(pos);
        if (!item) return;

        QString sessionId = item->data(Qt::UserRole).toString();
        QMenu menu(this);
        QAction* deleteAction = menu.addAction(QStringLiteral("删除对话"));
        connect(deleteAction, &QAction::triggered, this, [this, sessionId]() {
            emit deleteSessionRequested(sessionId);
        });
        menu.exec(m_listWidget->mapToGlobal(pos));
    });

    m_listWidget->setContextMenuPolicy(Qt::CustomContextMenu);
}

void SessionListWidget::refreshItemTexts()
{
    if (!m_listWidget)
        return;

    QFontMetrics fm(m_listWidget->font());
    int maxWidth = m_listWidget->viewport()->width() - 8;
    if (maxWidth < 80)
        maxWidth = 160;

    for (int i = 0; i < m_listWidget->count(); ++i) {
        QListWidgetItem* item = m_listWidget->item(i);
        const QString fullText = item->data(Qt::UserRole + 2).toString();
        if (fullText.isEmpty())
            continue;

        item->setText(fm.elidedText(fullText, Qt::ElideRight, maxWidth));
        item->setSizeHint(QSize(0, kSessionItemHeight));
    }
}

void SessionListWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    refreshItemTexts();
}

void SessionListWidget::loadSessions(const QList<ChatSession>& sessions)
{
    m_listWidget->clear();
    m_sessionItems.clear();

    for (const auto& session : sessions) {
        addSession(session);
    }
}

void SessionListWidget::addSessionItem(const ChatSession& session)
{
    QString displayText = session.title().isEmpty()
        ? QStringLiteral("新对话")
        : session.title();

    QListWidgetItem* item = new QListWidgetItem;
    item->setData(Qt::UserRole, session.id());
    item->setData(Qt::UserRole + 2, displayText);
    item->setToolTip(session.previewText(120));

    if (!session.messages().isEmpty()) {
        item->setData(Qt::UserRole + 1,
                      session.updatedAt().toString("MM-dd HH:mm"));
    }

    m_listWidget->addItem(item);
    m_sessionItems[session.id()] = item;
    refreshItemTexts();
}

void SessionListWidget::addSession(const ChatSession& session)
{
    if (m_sessionItems.contains(session.id()))
        return;
    addSessionItem(session);
}

void SessionListWidget::updateSession(const ChatSession& session)
{
    if (!m_sessionItems.contains(session.id()))
        return;

    QListWidgetItem* item = m_sessionItems[session.id()];
    const QString displayText = session.title().isEmpty()
        ? QStringLiteral("新对话")
        : session.title();
    item->setData(Qt::UserRole + 2, displayText);
    item->setToolTip(session.previewText(120));
    refreshItemTexts();
}

void SessionListWidget::removeSession(const QString& sessionId)
{
    if (m_sessionItems.contains(sessionId)) {
        QListWidgetItem* item = m_sessionItems.take(sessionId);
        int row = m_listWidget->row(item);
        m_listWidget->takeItem(row);
        delete item;
    }
}

void SessionListWidget::selectSession(const QString& sessionId)
{
    if (m_sessionItems.contains(sessionId)) {
        QListWidgetItem* item = m_sessionItems[sessionId];
        m_listWidget->setCurrentItem(item);
    }
}

void SessionListWidget::onItemClicked(QListWidgetItem* item)
{
    if (!item) return;
    QString sessionId = item->data(Qt::UserRole).toString();
    emit sessionSelected(sessionId);
}
