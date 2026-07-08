#ifndef MARKDOWNRENDERER_H
#define MARKDOWNRENDERER_H

#include <QString>
#include <QList>

struct MarkdownSegment {
    enum Type { Text, Code };
    Type type = Text;
    QString content;
    QString language;
};

/**
 * MarkdownRenderer - 将 Markdown 文本转换为 HTML 或分段结构
 */
class MarkdownRenderer {
public:
    MarkdownRenderer();

    QString toHtml(const QString& markdown) const;
    QString defaultStyleSheet() const;
    QString escapeHtml(const QString& text) const;
    QString appendToHtml(const QString& existingHtml, const QString& newMarkdown) const;

    // 拆分为文本段和代码段（代码段用 QPlainTextEdit 渲染，避免 Qt HTML 缺陷）
    QList<MarkdownSegment> parseSegments(const QString& markdown) const;

private:
    QString processBlocks(const QString& markdown) const;
    QString processInline(const QString& text) const;
    QString processCodeBlock(const QString& code, const QString& language) const;
    QString processTable(const QString& tableText) const;
    QString formatCodeLine(const QString& line) const;
};

#endif // MARKDOWNRENDERER_H
