#include "DocumentViewWidget.h"
#include <QApplication>
#include <QClipboard>
#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QStyleOption>
#include <QTextOption>

DocumentViewWidget::DocumentViewWidget(WrapMode wrap, QWidget* parent)
    : QWidget(parent)
    , m_wrapMode(wrap)
{
    m_doc = new QTextDocument(this);
    m_doc->setDocumentMargin(0);
    m_cursor = QTextCursor(m_doc);

    if (m_wrapMode == WidgetWidth) {
        QTextOption opt = m_doc->defaultTextOption();
        opt.setWrapMode(QTextOption::WordWrap);
        m_doc->setDefaultTextOption(opt);
    }

    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
}

void DocumentViewWidget::resetSelection()
{
    m_cursor = QTextCursor(m_doc);
    m_cursor.clearSelection();
    m_selecting = false;
}

void DocumentViewWidget::setPlainText(const QString& text)
{
    m_doc->setPlainText(text);
    resetSelection();
    updateDocumentHeight();
}

void DocumentViewWidget::setHtml(const QString& html)
{
    QFont bodyFont(QStringLiteral("Microsoft YaHei UI"), 14);
    m_doc->setDefaultFont(bodyFont);
    m_doc->setHtml(html);
    resetSelection();
    updateDocumentHeight();
}

void DocumentViewWidget::setDefaultStyleSheet(const QString& css)
{
    m_doc->setDefaultStyleSheet(css);
}

void DocumentViewWidget::setDocumentMargin(int margin)
{
    m_doc->setDocumentMargin(margin);
    updateDocumentHeight();
}

void DocumentViewWidget::syncDocumentWidth(int widgetWidth)
{
    const int margin = static_cast<int>(m_doc->documentMargin());
    if (m_wrapMode == NoWrap) {
        m_doc->setTextWidth(1000000.0);
        return;
    }

    const int contentWidth = qMax(widgetWidth - margin * 2, 1);
    m_doc->setTextWidth(contentWidth);
}

int DocumentViewWidget::contentHeightForWidth(int widgetWidth)
{
    const int margin = static_cast<int>(m_doc->documentMargin());

    if (m_wrapMode == NoWrap) {
        m_doc->setTextWidth(1000000.0);
    } else {
        const int contentWidth = qMax(widgetWidth - margin * 2, 1);
        m_doc->setTextWidth(contentWidth);
    }

    return static_cast<int>(m_doc->documentLayout()->documentSize().height()) + margin * 2;
}

void DocumentViewWidget::updateDocumentHeight()
{
    const int w = width() > 0 ? width() : sizeHint().width();
    syncDocumentWidth(w);

    const int h = qMax(contentHeightForWidth(w), 1);
    setMinimumHeight(h);
    setMaximumHeight(h);
    updateGeometry();
    update();
}

QSize DocumentViewWidget::sizeHint() const
{
    const int w = 400;
    const int h = const_cast<DocumentViewWidget*>(this)->contentHeightForWidth(w);
    return QSize(w, qMax(h, 1));
}

bool DocumentViewWidget::hasHeightForWidth() const
{
    return true;
}

int DocumentViewWidget::heightForWidth(int width) const
{
    return qMax(const_cast<DocumentViewWidget*>(this)->contentHeightForWidth(width), 1);
}

QTextCursor DocumentViewWidget::cursorAt(const QPoint& pos) const
{
    const int margin = static_cast<int>(m_doc->documentMargin());
    const_cast<DocumentViewWidget*>(this)->syncDocumentWidth(width());

    const QPointF docPos(pos.x() - margin, pos.y() - margin);
    int position = m_doc->documentLayout()->hitTest(docPos, Qt::FuzzyHit);
    if (position < 0) {
        position = m_doc->characterCount() > 0 ? m_doc->characterCount() - 1 : 0;
    }

    QTextCursor cursor(m_doc);
    cursor.setPosition(qBound(0, position, qMax(m_doc->characterCount() - 1, 0)));
    return cursor;
}

void DocumentViewWidget::appendSelectionToContext(
    QAbstractTextDocumentLayout::PaintContext* ctx) const
{
    if (!ctx || !m_cursor.hasSelection()) {
        return;
    }

    QAbstractTextDocumentLayout::Selection selection;
    selection.cursor = m_cursor;
    selection.format.setBackground(QColor("#b4d5fe"));
    ctx->selections.append(selection);
}

void DocumentViewWidget::paintEvent(QPaintEvent* event)
{
    QPainter painter(this);
    painter.setClipRect(event->rect());
    painter.setRenderHint(QPainter::TextAntialiasing);

    QStyleOption opt;
    opt.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &painter, this);

    const int margin = static_cast<int>(m_doc->documentMargin());
    syncDocumentWidth(width());

    painter.translate(margin, margin);

    QAbstractTextDocumentLayout::PaintContext ctx;
    ctx.clip.setRect(0, 0, width() - margin * 2, height() - margin * 2);
    appendSelectionToContext(&ctx);
    m_doc->documentLayout()->draw(&painter, ctx);
}

void DocumentViewWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateDocumentHeight();
}

void DocumentViewWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    setFocus();
    m_cursor = cursorAt(event->pos());
    m_cursor.clearSelection();
    m_selecting = true;
    update();
    event->accept();
}

void DocumentViewWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_selecting || !(event->buttons() & Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    QTextCursor endCursor = cursorAt(event->pos());
    m_cursor.setPosition(endCursor.position(), QTextCursor::KeepAnchor);
    update();
    event->accept();
}

void DocumentViewWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_selecting = false;
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void DocumentViewWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseDoubleClickEvent(event);
        return;
    }

    setFocus();
    m_cursor = cursorAt(event->pos());
    m_cursor.select(QTextCursor::WordUnderCursor);
    m_selecting = false;
    update();
    event->accept();
}

void DocumentViewWidget::copySelection() const
{
    if (!m_cursor.hasSelection()) {
        return;
    }

    QApplication::clipboard()->setText(m_cursor.selectedText());
}

void DocumentViewWidget::keyPressEvent(QKeyEvent* event)
{
    if (event->matches(QKeySequence::Copy)) {
        copySelection();
        event->accept();
        return;
    }

    if (event->matches(QKeySequence::SelectAll)) {
        m_cursor = QTextCursor(m_doc);
        m_cursor.select(QTextCursor::Document);
        update();
        event->accept();
        return;
    }

    QWidget::keyPressEvent(event);
}

void DocumentViewWidget::contextMenuEvent(QContextMenuEvent* event)
{
    QMenu menu(this);
    QAction* copyAction = menu.addAction(QStringLiteral("复制"));
    copyAction->setEnabled(m_cursor.hasSelection());
    copyAction->setShortcut(QKeySequence::Copy);

    QAction* chosen = menu.exec(event->globalPos());
    if (chosen == copyAction) {
        copySelection();
    }
}
