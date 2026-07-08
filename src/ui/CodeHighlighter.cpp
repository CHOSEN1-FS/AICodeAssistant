#include "CodeHighlighter.h"

CodeHighlighter::CodeHighlighter(QTextDocument* parent)
    : QSyntaxHighlighter(parent)
{
    setupRules();
}

void CodeHighlighter::setLanguage(Language lang)
{
    m_language = lang;
    setupRules();
}

CodeHighlighter::Language CodeHighlighter::detectLanguage(const QString& extension)
{
    static const QHash<QString, Language> extMap = {
        {"c",    Cpp}, {"h",    Cpp}, {"cpp",  Cpp}, {"hpp",  Cpp},
        {"cc",   Cpp}, {"cxx",  Cpp}, {"hxx",  Cpp},
        {"py",   Python},
        {"js",   JavaScript}, {"jsx",  JavaScript},
        {"ts",   TypeScript}, {"tsx",  TypeScript},
        {"java", Java},
        {"swift", Swift},
        {"kt",   Kotlin}, {"kts",  Kotlin},
        {"go",   Go},
        {"rs",   Rust},
        {"sql",  SQL},
        {"sh",   Shell}, {"bash", Shell},
        {"html", HTML}, {"htm",  HTML},
        {"css",  CSS}, {"scss", CSS}, {"less", CSS},
        {"json", JSON},
        {"yaml", YAML}, {"yml",  YAML},
        {"md",   Markdown},
    };
    return extMap.value(extension.toLower(), Generic);
}

void CodeHighlighter::setupRules()
{
    m_rules.clear();

    // 浅色主题（适配 #f6f8fa 代码块背景，GitHub Light 风格）
    QColor commentColor("#6a737d");
    QColor stringColor("#032f62");
    QColor numberColor("#005cc5");
    QColor keywordColor("#d73a49");
    QColor typeColor("#22863a");
    QColor functionColor("#6f42c1");
    QColor builtinColor("#005cc5");
    QColor operatorColor("#393939");
    QColor preprocessingColor("#6f42c1");

    // 设置语言特定的注释风格
    switch (m_language) {
    case Python:
        m_singleLineComment = "#";
        m_multiLineCommentStart = "\"\"\"";
        m_multiLineCommentEnd = "\"\"\"";
        break;
    case HTML:
        m_singleLineComment.clear();
        m_multiLineCommentStart = "<!--";
        m_multiLineCommentEnd = "-->";
        break;
    case SQL:
        m_singleLineComment = "--";
        m_multiLineCommentStart = "/*";
        m_multiLineCommentEnd = "*/";
        break;
    case Shell:
        m_singleLineComment = "#";
        m_multiLineCommentStart.clear();
        m_multiLineCommentEnd.clear();
        break;
    default:
        m_singleLineComment = "//";
        m_multiLineCommentStart = "/*";
        m_multiLineCommentEnd = "*/";
        break;
    }

    // 数字
    addRule("\\b[0-9]+\\.?[0-9]*(f|F|L|l|u|U)?\\b", numberColor);
    addRule("\\b0[xX][0-9a-fA-F]+\\b", numberColor);

    // 字符串 - 双引号
    addRule("\"[^\"]*\"", stringColor);
    // 字符串 - 单引号
    addRule("'[^']*'", stringColor);

    // 注释 - 单行
    if (!m_singleLineComment.isEmpty()) {
        QString escaped = QRegularExpression::escape(m_singleLineComment);
        addRule(escaped + "[^\n]*", commentColor);
    }

    // 语言特定关键字
    auto addKeywords = [&](const QStringList& words, const QColor& color) {
        for (const auto& word : words) {
            addRule("\\b" + word + "\\b", color, true);
        }
    };

    // 通用关键字（所有语言）
    QStringList commonKeywords = {
        "if", "else", "for", "while", "do", "switch", "case", "break",
        "continue", "return", "try", "catch", "finally", "throw",
        "class", "struct", "enum", "interface", "protocol", "extension",
        "import", "include", "package", "namespace", "using",
        "public", "private", "protected", "static", "const", "final",
        "virtual", "override", "abstract", "explicit",
        "new", "delete", "sizeof", "typedef", "template",
        "this", "super", "self",
        "true", "false", "null", "nullptr", "nil", "None", "undefined",
        "in", "of", "as", "is", "where",
        "async", "await", "yield",
        "export", "default",
        "let", "var", "def", "fun", "func", "fn",
    };
    addKeywords(commonKeywords, keywordColor);

    // 语言特定关键字
    switch (m_language) {
    case Python:
        addKeywords({"def", "class", "return", "yield", "import", "from",
                      "if", "elif", "else", "for", "while", "break", "continue",
                      "try", "except", "finally", "raise", "with", "as",
                      "pass", "lambda", "global", "nonlocal", "assert",
                      "async", "await", "True", "False", "None",
                      "self", "cls", "print"},
                     keywordColor);
        addKeywords({"int", "float", "str", "bool", "list", "dict", "set",
                      "tuple", "range", "len", "type", "object",
                      "Exception", "ValueError", "TypeError", "KeyError"},
                     typeColor);
        break;
    case Cpp:
        addKeywords({"int", "float", "double", "char", "bool", "void",
                      "long", "short", "unsigned", "signed", "size_t",
                      "auto", "register", "volatile", "mutable",
                      "std", "string", "vector", "map", "set",
                      "shared_ptr", "unique_ptr", "weak_ptr",
                      "int8_t", "int16_t", "int32_t", "int64_t",
                      "uint8_t", "uint16_t", "uint32_t", "uint64_t"},
                     typeColor);
        break;
    case JavaScript:
    case TypeScript:
        addKeywords({"const", "let", "var", "function", "class", "return",
                      "if", "else", "for", "while", "do", "switch", "case",
                      "break", "continue", "try", "catch", "finally",
                      "throw", "new", "this", "super", "typeof", "instanceof",
                      "async", "await", "yield", "import", "export", "from",
                      "of", "in", "as", "true", "false", "null", "undefined",
                      "void", "delete"},
                     keywordColor);
        if (m_language == TypeScript) {
            addKeywords({"interface", "type", "enum", "namespace", "module",
                          "declare", "abstract", "readonly",
                          "string", "number", "boolean", "any", "never",
                          "void", "unknown", "null", "undefined",
                          "Record", "Partial", "Required", "Pick", "Omit"},
                         typeColor);
        }
        break;
    case Java:
        addKeywords({"public", "private", "protected", "static", "final",
                      "class", "interface", "extends", "implements",
                      "abstract", "synchronized", "volatile", "transient",
                      "package", "import", "new", "this", "super",
                      "if", "else", "for", "while", "do", "switch", "case",
                      "break", "continue", "return", "try", "catch", "finally",
                      "throw", "throws", "assert",
                      "true", "false", "null", "void",
                      "int", "long", "float", "double", "char", "boolean",
                      "byte", "short", "String", "Object", "Integer"},
                     keywordColor);
        addKeywords({"int", "long", "float", "double", "char", "boolean",
                      "byte", "short", "String", "Object", "void",
                      "List", "ArrayList", "Map", "HashMap", "Set", "HashSet"},
                     typeColor);
        break;
    default:
        break;
    }

    // 函数调用（标识符后跟括号）
    addRule("\\b([a-zA-Z_][a-zA-Z0-9_]*)\\s*(?=\\()", functionColor);

    // 预处理指令（#include, #define 等）
    addRule("^\\s*#[a-zA-Z]+", preprocessingColor);
    addRule("#include\\s*<[^>]+>", preprocessingColor);

    // 注释 - 多行（用状态机处理，见 highlightBlock）
    m_commentStartExpr = QRegularExpression(
        QRegularExpression::escape(m_multiLineCommentStart));
    m_commentEndExpr = QRegularExpression(
        QRegularExpression::escape(m_multiLineCommentEnd));
}

void CodeHighlighter::addRule(const QString& pattern, const QColor& color, bool bold)
{
    HighlightRule rule;
    rule.pattern = QRegularExpression(pattern);
    rule.format.setForeground(color);
    if (bold)
        rule.format.setFontWeight(QFont::Bold);
    m_rules.append(rule);
}

void CodeHighlighter::highlightBlock(const QString& text)
{
    // 应用所有普通规则
    for (const auto& rule : m_rules) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    // 处理多行注释
    if (m_multiLineCommentStart.isEmpty() || m_multiLineCommentEnd.isEmpty())
        return;

    setCurrentBlockState(0);

    int startIndex = 0;
    if (previousBlockState() != 1) {
        // 不在注释中，找开始
        QRegularExpressionMatch match = m_commentStartExpr.match(text);
        if (!match.hasMatch())
            return;
        startIndex = match.capturedStart();
    }

    // 找结束
    QRegularExpressionMatch endMatch = m_commentEndExpr.match(text, startIndex + 1);
    int commentLength;
    if (endMatch.hasMatch()) {
        commentLength = endMatch.capturedEnd() - startIndex;
    } else {
        setCurrentBlockState(1);
        commentLength = text.length() - startIndex;
    }

    QTextCharFormat commentFormat;
    commentFormat.setForeground(QColor("#6a737d"));
    setFormat(startIndex, commentLength, commentFormat);
}
