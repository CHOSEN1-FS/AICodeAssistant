#include "ThemeManager.h"
#include <QFile>

const QColor ThemeManager::PrimaryColor("#b8d4b8");
const QColor ThemeManager::PrimaryDark("#8cb08c");
const QColor ThemeManager::PrimaryLight("#e8f0e8");
const QColor ThemeManager::BackgroundColor("#f5f0eb");
const QColor ThemeManager::CardColor("#ede5dd");
const QColor ThemeManager::TextColor("#5a5a5a");
const QColor ThemeManager::TextSecondary("#a09080");
const QColor ThemeManager::BorderColor("#e0d8d0");
const QColor ThemeManager::SuccessColor("#b5d6b5");
const QColor ThemeManager::WarningColor("#f5d6a0");
const QColor ThemeManager::ErrorColor("#e8a0a0");

void ThemeManager::loadStyleSheet(QApplication* app)
{
    if (!app)
        return;

    QString styleSheet;

    // 从资源文件加载 .qss
    QFile qssFile(":/styles/style.qss");
    if (qssFile.open(QFile::ReadOnly | QFile::Text)) {
        styleSheet = QString::fromUtf8(qssFile.readAll());
        qssFile.close();
    }

    if (!styleSheet.isEmpty()) {
        app->setStyleSheet(styleSheet);
    }
}
