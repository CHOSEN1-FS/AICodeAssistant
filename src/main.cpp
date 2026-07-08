#include <QApplication>
#include <QDir>
#include <QStandardPaths>
#include "MainWindow.h"
#include "ThemeManager.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // 设置应用元信息
    app.setApplicationName("AI 代码助手");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("AICodeAssistant");

    // 创建数据目录
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(dataDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    // 加载主题样式
    ThemeManager::loadStyleSheet(&app);

    // 创建并显示主窗口
    MainWindow mainWindow;
    mainWindow.show();

    return app.exec();
}
