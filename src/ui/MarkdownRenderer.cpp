#include "MarkdownRenderer.h"
#include <QRegularExpression>
#include <QStringList>

MarkdownRenderer::MarkdownRenderer()
{
}

QString MarkdownRenderer::escapeHtml(const QString& text) const
{
    QString result = text;
    result.replace("&", "&amp;");
    result.replace("<", "&lt;");
    result.replace(">", "&gt;");
    result.replace("\"", "&quot;");
    return result;
}

QString MarkdownRenderer::formatCodeLine(const QString& line) const
{
    QString indent;
    int i = 0;
    while (i < line.length() && line[i] == ' ') {
        indent += "&nbsp;";
        ++i;
    }
    return indent + escapeHtml(line.mid(i));
}

QString MarkdownRenderer::defaultStyleSheet() const
{
    return QStringLiteral(
        "body { font-family: 'Microsoft YaHei UI', 'Microsoft YaHei', 'Segoe UI', sans-serif; "
        "  font-size: 14px; line-height: 1.7; color: #374151; margin: 0; padding: 0; }"
        "p, li, span, div, td, th { color: #374151; }"
        "strong, b { font-weight: 600; color: #2d3748; }"
        "em, i { color: #4a5568; }"
        "p { margin: 6px 0; }"
        "h1, h2, h3, h4 { margin: 12px 0 6px 0; font-weight: 600; color: #2d3748; }"
        "h1 { font-size: 16px; } h2 { font-size: 15px; } h3 { font-size: 14px; }"
        "ul, ol { padding-left: 20px; margin: 6px 0; }"
        "li { margin: 3px 0; }"
        "a { color: #6b8b6b; text-decoration: none; }"
        "blockquote { border-left: 3px solid #b8d4b8; margin: 8px 0; padding: 2px 12px; "
        "  color: #4a5568; background-color: #ede5dd; }"
        "hr { border: none; border-top: 1px solid #e0d8d0; margin: 12px 0; }"
        "table { border-collapse: collapse; margin: 8px 0; width: 100%; }"
        "th, td { border: 1px solid #e0d8d0; padding: 6px 10px; text-align: left; }"
        "th { background-color: #ede5dd; font-weight: 600; color: #2d3748; }"
    );
}

QList<MarkdownSegment> MarkdownRenderer::parseSegments(const QString& markdown) const
{
    QList<MarkdownSegment> segments;
    if (markdown.isEmpty())
        return segments;

    QStringList lines = markdown.split('\n');
    bool inCodeBlock = false;
    QString codeLanguage;
    QString codeContent;
    QString textBuffer;

    auto flushText = [&]() {
        if (!textBuffer.trimmed().isEmpty()) {
            MarkdownSegment seg;
            seg.type = MarkdownSegment::Text;
            seg.content = textBuffer;
            segments.append(seg);
        }
        textBuffer.clear();
    };

    for (int i = 0; i < lines.size(); ++i) {
        const QString& line = lines[i];
        QRegularExpression codeFenceRe("^```([\\w+#.-]*)\\s*$");
        auto match = codeFenceRe.match(line.trimmed());

        if (match.hasMatch()) {
            if (!inCodeBlock) {
                flushText();
                inCodeBlock = true;
                codeLanguage = match.captured(1);
                codeContent.clear();
            } else {
                MarkdownSegment seg;
                seg.type = MarkdownSegment::Code;
                seg.content = codeContent;
                seg.language = codeLanguage;
                segments.append(seg);
                inCodeBlock = false;
                codeLanguage.clear();
                codeContent.clear();
            }
            continue;
        }

        if (inCodeBlock) {
            if (!codeContent.isEmpty())
                codeContent += '\n';
            codeContent += line;
            continue;
        }

        if (!textBuffer.isEmpty())
            textBuffer += '\n';
        textBuffer += line;
    }

    if (inCodeBlock) {
        MarkdownSegment seg;
        seg.type = MarkdownSegment::Code;
        seg.content = codeContent;
        seg.language = codeLanguage;
        segments.append(seg);
    } else {
        flushText();
    }

    return segments;
}

QString MarkdownRenderer::toHtml(const QString& markdown) const
{
    if (markdown.isEmpty())
        return QString();

    const QString body = processBlocks(markdown);
    return QStringLiteral(
        "<html><head></head>"
        "<body style=\"color:#374151; font-family:'Microsoft YaHei UI','Segoe UI',sans-serif; "
        "font-size:14px; line-height:1.7; margin:0; padding:0;\">%1</body></html>"
    ).arg(body);
}

QString MarkdownRenderer::appendToHtml(const QString& existingHtml, const QString& newMarkdown) const
{
    if (existingHtml.isEmpty())
        return toHtml(newMarkdown);
    return existingHtml + processBlocks(newMarkdown);
}

QString MarkdownRenderer::processBlocks(const QString& markdown) const
{
    QString html;
    QStringList lines = markdown.split('\n');

    bool inCodeBlock = false;
    bool inTable = false;
    QString codeLanguage;
    QString codeContent;
    QStringList tableLines;
    bool inList = false;
    QString listType;

    for (int i = 0; i < lines.size(); ++i) {
        const QString& line = lines[i];

        QRegularExpression codeFenceRe("^```([\\w+#.-]*)\\s*$");
        auto match = codeFenceRe.match(line.trimmed());
        if (match.hasMatch()) {
            if (!inCodeBlock) {
                inCodeBlock = true;
                codeLanguage = match.captured(1);
                codeContent.clear();
            } else {
                inCodeBlock = false;
                codeLanguage.clear();
            }
            continue;
        }

        if (inCodeBlock)
            continue;

        if (line.trimmed().isEmpty()) {
            if (inList) {
                html += (listType == "ul") ? "</ul>\n" : "</ol>\n";
                inList = false;
            }
            if (inTable && !tableLines.isEmpty()) {
                html += processTable(tableLines.join("\n"));
                tableLines.clear();
                inTable = false;
            }
            continue;
        }

        if (line.contains('|') && line.count('|') >= 2) {
            inTable = true;
            tableLines.append(line);
            continue;
        } else if (inTable) {
            html += processTable(tableLines.join("\n"));
            tableLines.clear();
            inTable = false;
        }

        QRegularExpression headingRe("^(#{1,6})\\s+(.+)\\s*$");
        auto headingMatch = headingRe.match(line);
        if (headingMatch.hasMatch()) {
            if (inList) {
                html += (listType == "ul") ? "</ul>\n" : "</ol>\n";
                inList = false;
            }
            int level = qMin(headingMatch.captured(1).length(), 4);
            QString text = processInline(headingMatch.captured(2));
            html += QStringLiteral("<h%1 style=\"color:#2d3748; font-weight:600;\">%2</h%1>\n")
                        .arg(level).arg(text);
            continue;
        }

        QRegularExpression hrRe("^[-*_]{3,}\\s*$");
        if (hrRe.match(line).hasMatch()) {
            html += "<hr/>\n";
            continue;
        }

        QRegularExpression blockquoteRe("^>\\s?(.*)$");
        auto bqMatch = blockquoteRe.match(line);
        if (bqMatch.hasMatch()) {
            html += QStringLiteral(
                "<blockquote style=\"color:#4a5568; border-left:3px solid #b8d4b8; "
                "margin:8px 0; padding:2px 12px;\">%1</blockquote>\n"
            ).arg(processInline(bqMatch.captured(1)));
            continue;
        }

        QRegularExpression ulRe("^[\\s]*[-*+]\\s+(.+)$");
        auto ulMatch = ulRe.match(line);
        if (ulMatch.hasMatch()) {
            if (!inList) {
                html += "<ul>\n";
                inList = true;
                listType = "ul";
            }
            html += QStringLiteral("<li style=\"color:#374151;\">%1</li>\n").arg(processInline(ulMatch.captured(1)));
            continue;
        }

        QRegularExpression olRe("^[\\s]*\\d+\\.\\s+(.+)$");
        auto olMatch = olRe.match(line);
        if (olMatch.hasMatch()) {
            if (!inList) {
                html += "<ol>\n";
                inList = true;
                listType = "ol";
            }
            html += QStringLiteral("<li style=\"color:#374151;\">%1</li>\n").arg(processInline(olMatch.captured(1)));
            continue;
        }

        if (inList) {
            html += (listType == "ul") ? "</ul>\n" : "</ol>\n";
            inList = false;
        }

        html += QStringLiteral("<p style=\"color:#374151; margin:6px 0;\">%1</p>\n").arg(processInline(line));
    }

    if (inList)
        html += (listType == "ul") ? "</ul>\n" : "</ol>\n";
    if (inTable && !tableLines.isEmpty())
        html += processTable(tableLines.join("\n"));

    return html;
}

QString MarkdownRenderer::processInline(const QString& text) const
{
    if (text.isEmpty())
        return QString();

    QString result = escapeHtml(text);

    {
        QString processed;
        int pos = 0;
        int backtick = result.indexOf('`');
        while (backtick != -1) {
            processed += result.mid(pos, backtick - pos);
            int end = result.indexOf('`', backtick + 1);
            if (end == -1) {
                processed += result.mid(backtick);
                break;
            }
            QString code = result.mid(backtick + 1, end - backtick - 1);
            processed += QStringLiteral(
                "<span style=\"background-color:#eef2ff; color:#3730a3; padding:1px 5px; "
                "font-family:'Consolas',monospace; font-size:13px;\">%1</span>"
            ).arg(code);
            pos = end + 1;
            backtick = result.indexOf('`', pos);
        }
        if (pos < result.length())
            processed += result.mid(pos);
        result = processed;
    }

    {
        QRegularExpression linkRe("\\[([^\\]]+)\\]\\(([^)]+)\\)");
        result.replace(linkRe, "<a href=\"\\2\" style=\"color:#6b8b6b;\">\\1</a>");
    }
    {
        QRegularExpression boldRe("\\*\\*(.+?)\\*\\*");
        result.replace(boldRe, "<strong style=\"color:#2d3748; font-weight:600;\">\\1</strong>");
        QRegularExpression boldRe2("__(.+?)__");
        result.replace(boldRe2, "<strong style=\"color:#2d3748; font-weight:600;\">\\1</strong>");
    }
    {
        QRegularExpression italicRe("(?<!\\*)\\*(?!\\*)(.+?)(?<!\\*)\\*(?!\\*)");
        result.replace(italicRe, "<em style=\"color:#4a5568;\">\\1</em>");
        QRegularExpression italicRe2("(?<!_)_(?!_)(.+?)(?<!_)_(?!_)");
        result.replace(italicRe2, "<em style=\"color:#4a5568;\">\\1</em>");
    }
    {
        QRegularExpression strikeRe("~~(.+?)~~");
        result.replace(strikeRe, "<del>\\1</del>");
    }

    return result;
}

QString MarkdownRenderer::processCodeBlock(const QString& code, const QString& language) const
{
    Q_UNUSED(code);
    Q_UNUSED(language);
    return QString();
}

QString MarkdownRenderer::processTable(const QString& tableText) const
{
    QStringList lines = tableText.split('\n');
    if (lines.size() < 2)
        return QStringLiteral("<p>%1</p>").arg(escapeHtml(tableText));

    QString html = "<table>\n";
    QStringList headers;
    {
        QStringList cells = lines[0].split('|', Qt::SkipEmptyParts);
        for (const auto& cell : cells)
            headers << processInline(cell.trimmed());
    }

    if (lines.size() > 1) {
        QStringList sepCells = lines[1].split('|', Qt::SkipEmptyParts);
        bool isSeparator = true;
        for (const auto& cell : sepCells) {
            if (!cell.trimmed().contains('-')) {
                isSeparator = false;
                break;
            }
        }
        if (isSeparator) {
            if (!headers.isEmpty()) {
                html += "<thead><tr>\n";
                for (const auto& h : headers)
                    html += QStringLiteral("<th>%1</th>\n").arg(h);
                html += "</tr></thead>\n";
            }
            html += "<tbody>\n";
            for (int i = 2; i < lines.size(); ++i) {
                if (lines[i].trimmed().isEmpty()) continue;
                QStringList cells = lines[i].split('|', Qt::SkipEmptyParts);
                if (cells.isEmpty()) continue;
                html += "<tr>\n";
                for (const auto& cell : cells)
                    html += QStringLiteral("<td>%1</td>\n").arg(processInline(cell.trimmed()));
                html += "</tr>\n";
            }
            html += "</tbody>\n";
        } else {
            return QStringLiteral("<p>%1</p>").arg(escapeHtml(tableText));
        }
    }

    html += "</table>\n";
    return html;
}
