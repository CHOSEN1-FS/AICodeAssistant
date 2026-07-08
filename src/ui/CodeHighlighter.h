#ifndef CODEHIGHLIGHTER_H
#define CODEHIGHLIGHTER_H

#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QRegularExpression>
#include <QHash>
#include <QVector>

/**
 * CodeHighlighter - QSyntaxHighlighter 实现
 * 支持多语言代码语法高亮
 *
 * 可直接绑定到 QTextEdit / QPlainTextEdit / QTextDocument
 */
class CodeHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    enum Language {
        Generic,
        Cpp,        // C, C++
        Python,
        JavaScript,
        TypeScript,
        Java,
        Swift,
        Go,
        Rust,
        Kotlin,
        SQL,
        Shell,
        HTML,
        CSS,
        JSON,
        YAML,
        Markdown
    };

    explicit CodeHighlighter(QTextDocument* parent = nullptr);

    void setLanguage(Language lang);
    Language language() const { return m_language; }

    // 根据文件扩展名推断语言
    static Language detectLanguage(const QString& extension);

protected:
    void highlightBlock(const QString& text) override;

private:
    struct HighlightRule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };

    void setupRules();
    void addRule(const QString& pattern, const QColor& color, bool bold = false);
    void setupKeywords(const QStringList& keywords, const QColor& color, bool bold = true);
    void setupTypes(const QStringList& types, const QColor& color);
    void setupBuiltins(const QStringList& builtins, const QColor& color);

    Language m_language = Generic;

    // 注释风格（单行/多行）随语言不同
    QString m_singleLineComment = "//";
    QString m_multiLineCommentStart = "/*";
    QString m_multiLineCommentEnd = "*/";

    QVector<HighlightRule> m_rules;

    QRegularExpression m_commentStartExpr;
    QRegularExpression m_commentEndExpr;
};

#endif // CODEHIGHLIGHTER_H
