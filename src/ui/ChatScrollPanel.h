#ifndef CHATSCROLLPANEL_H
#define CHATSCROLLPANEL_H

#include <QWidget>

class ChatScrollPanel : public QWidget {
    Q_OBJECT
public:
    explicit ChatScrollPanel(QWidget* parent = nullptr);

    void setContentWidget(QWidget* widget);
    QWidget* contentWidget() const { return m_content; }
    void scrollToBottom();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void updateScrollLimits();
    void applyScrollOffset();

    QWidget* m_content = nullptr;
    int m_scrollOffset = 0;
    int m_maxScroll = 0;
};

#endif // CHATSCROLLPANEL_H
