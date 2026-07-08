#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QString>
#include <QColor>
#include <QApplication>

class ThemeManager {
public:
    // 加载 QSS 样式文件
    static void loadStyleSheet(QApplication* app);

    // 主题色常量
    static const QColor PrimaryColor;
    static const QColor PrimaryDark;
    static const QColor PrimaryLight;
    static const QColor BackgroundColor;
    static const QColor CardColor;
    static const QColor TextColor;
    static const QColor TextSecondary;
    static const QColor BorderColor;
    static const QColor SuccessColor;
    static const QColor WarningColor;
    static const QColor ErrorColor;
};

#endif // THEMEMANAGER_H
