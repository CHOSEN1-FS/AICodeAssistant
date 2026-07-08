#ifndef SESSIONLISTWIDGET_H
#define SESSIONLISTWIDGET_H

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QMap>
#include "ChatSession.h"

/**
 * SessionListWidget - 对话历史列表侧边栏
 *
 * 显示所有历史会话，支持切换、新建、删除
 */
class SessionListWidget : public QWidget {
    Q_OBJECT
public:
    explicit SessionListWidget(QWidget* parent = nullptr);

    // 加载会话列表
    void loadSessions(const QList<ChatSession>& sessions);

    // 添加一个新会话到列表
    void addSession(const ChatSession& session);

    // 更新列表中某个会话的显示
    void updateSession(const ChatSession& session);

    // 移除某个会话
    void removeSession(const QString& sessionId);

    // 高亮当前选中的会话
    void selectSession(const QString& sessionId);

protected:
    void resizeEvent(QResizeEvent* event) override;

signals:
    void sessionSelected(const QString& sessionId);
    void newSessionRequested();
    void deleteSessionRequested(const QString& sessionId);

private slots:
    void onItemClicked(QListWidgetItem* item);

private:
    void setupUi();
    void refreshItemTexts();
    void addSessionItem(const ChatSession& session);

    QListWidget* m_listWidget = nullptr;
    QPushButton* m_newSessionBtn = nullptr;
    QMap<QString, QListWidgetItem*> m_sessionItems;
};

#endif // SESSIONLISTWIDGET_H
