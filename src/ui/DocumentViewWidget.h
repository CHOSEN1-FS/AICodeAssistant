#ifndef DOCUMENTVIEWWIDGET_H
#define DOCUMENTVIEWWIDGET_H

#include <QWidget>
#include <QTextDocument>
#include <QTextCursor>
#include <QAbstractTextDocumentLayout>

class QMouseEvent;
class QKeyEvent;
class QContextMenuEvent;

class DocumentViewWidget : public QWidget {
    Q_OBJECT
public:
    enum WrapMode {
        NoWrap,
        WidgetWidth
    };

    explicit DocumentViewWidget(WrapMode wrap = WidgetWidth, QWidget* parent = nullptr);

    QTextDocument* document() const { return m_doc; }
    void setPlainText(const QString& text);
    void setHtml(const QString& html);
    void setDefaultStyleSheet(const QString& css);
    void setDocumentMargin(int margin);
    void updateDocumentHeight();

    QSize sizeHint() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private:
    void syncDocumentWidth(int widgetWidth);
    int contentHeightForWidth(int widgetWidth);
    QTextCursor cursorAt(const QPoint& pos) const;
    void resetSelection();
    void copySelection() const;
    void appendSelectionToContext(QAbstractTextDocumentLayout::PaintContext* ctx) const;

    WrapMode m_wrapMode;
    QTextDocument* m_doc = nullptr;
    QTextCursor m_cursor;
    bool m_selecting = false;
};

#endif // DOCUMENTVIEWWIDGET_H
