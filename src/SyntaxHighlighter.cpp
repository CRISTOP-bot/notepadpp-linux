#include "SyntaxHighlighter.h"

SyntaxHighlighter::SyntaxHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent) {
    m_keywordFormat.setForeground(QColor(0, 0, 200));
    m_keywordFormat.setFontWeight(QFont::Bold);

    m_classFormat.setForeground(QColor(0, 128, 128));
    m_classFormat.setFontWeight(QFont::Bold);

    m_singleLineCommentFormat.setForeground(QColor(0, 128, 0));
    m_singleLineCommentFormat.setFontItalic(true);

    m_multiCommentFormat.setForeground(QColor(0, 128, 0));
    m_multiCommentFormat.setFontItalic(true);

    m_quotationFormat.setForeground(QColor(163, 21, 21));

    m_functionFormat.setForeground(QColor(121, 94, 38));

    m_numberFormat.setForeground(QColor(9, 134, 88));

    m_preprocessorFormat.setForeground(QColor(128, 64, 0));

    m_tagFormat.setForeground(QColor(0, 0, 200));
    m_tagFormat.setFontWeight(QFont::Bold);

    m_attrFormat.setForeground(QColor(255, 0, 0));

    m_valueFormat.setForeground(QColor(163, 21, 21));
}

void SyntaxHighlighter::clearRules() {
    m_rules.clear();
    m_hasMultiComment = false;
}

void SyntaxHighlighter::addKeywords(const QStringList &words, const QTextCharFormat &fmt) {
    for (const QString &w : words) {
        Rule r;
        r.pattern = QRegularExpression(QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(w)));
        r.format = fmt;
        m_rules.append(r);
    }
}

void SyntaxHighlighter::setLanguage(const QString &lang) {
    m_lang = lang;
    buildRules();
    rehighlight();
}

void SyntaxHighlighter::buildRules() {
    clearRules();
    QString l = m_lang.toLower();

    auto addLineComment = [&](const QString &prefix) {
        Rule r;
        r.pattern = QRegularExpression(QRegularExpression::escape(prefix) + "[^\n]*");
        r.format = m_singleLineCommentFormat;
        m_rules.append(r);
    };
    auto addDoubleQuoted = [&]() {
        Rule r; r.pattern = QRegularExpression(QStringLiteral("\"([^\"\\\\]|\\\\.)*\"")); r.format = m_quotationFormat; m_rules.append(r);
    };
    auto addSingleQuoted = [&]() {
        Rule r; r.pattern = QRegularExpression(QStringLiteral("'([^'\\\\]|\\\\.)*'")); r.format = m_quotationFormat; m_rules.append(r);
    };
    auto addNumbers = [&]() {
        Rule r; r.pattern = QRegularExpression(QStringLiteral("\\b[0-9]+(\\.[0-9]+)?([eE][+-]?[0-9]+)?\\b")); r.format = m_numberFormat; m_rules.append(r);
        Rule h; h.pattern = QRegularExpression(QStringLiteral("\\b0x[0-9A-Fa-f]+\\b")); h.format = m_numberFormat; m_rules.append(h);
    };
    auto addCStyleComments = [&]() {
        addLineComment("//");
        m_commentStart = QRegularExpression(QStringLiteral("/\\*"));
        m_commentEnd = QRegularExpression(QStringLiteral("\\*/"));
        m_hasMultiComment = true;
    };
    auto addFunctions = [&]() {
        Rule r; r.pattern = QRegularExpression(QStringLiteral("\\b[A-Za-z_][A-Za-z0-9_]*(?=\\s*\\()")); r.format = m_functionFormat; m_rules.append(r);
    };

    if (l == "c" || l == "c++" || l == "cpp" || l == "c/c++" || l == "java" || l == "javascript" || l == "js" || l == "typescript" || l == "ts" || l == "c#" || l == "cs" || l == "go" || l == "rust" || l == "php" || l == "kotlin" || l == "swift") {
        QStringList common = {"if","else","for","while","do","switch","case","break","continue","return","class","struct","public","private","protected","static","const","void","int","float","double","char","bool","true","false","null","nullptr","new","delete","try","catch","throw","import","package","using","namespace","template","typename","virtual","override","enum","typedef","sizeof","this","auto","unsigned","signed","long","short"};
        if (l == "javascript" || l == "js" || l == "typescript" || l == "ts") {
            common += {"function","var","let","const","async","await","yield","export","default","from","extends","super","of","in","typeof","instanceof","undefined","=>"};
        }
        if (l == "python") { /* handled below */ }
        if (l == "java" || l == "kotlin") common += {"final","abstract","interface","implements","extends","throws","synchronized","volatile"};
        if (l == "go") common += {"func","defer","go","chan","select","map","range","type","interface","package","fallthrough"};
        if (l == "rust") common += {"fn","let","mut","pub","mod","use","impl","trait","where","match","loop","move","ref","self","Self","crate","super","as","in"};
        addKeywords(common, m_keywordFormat);
        addFunctions();
        addNumbers();
        addDoubleQuoted();
        addSingleQuoted();
        addCStyleComments();
        if (l == "c" || l == "c++" || l == "cpp" || l == "c/c++") {
            Rule r; r.pattern = QRegularExpression(QStringLiteral("^\\s*#\\s*[a-zA-Z_]+.*")); r.format = m_preprocessorFormat; m_rules.append(r);
        }
    } else if (l == "python" || l == "py") {
        addKeywords({"def","class","if","elif","else","for","while","try","except","finally","with","as","import","from","return","yield","raise","pass","break","continue","and","or","not","in","is","None","True","False","lambda","global","nonlocal","async","await","self","match","case"}, m_keywordFormat);
        addFunctions();
        addNumbers();
        addDoubleQuoted();
        addSingleQuoted();
        // triple quotes simple
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("\"\"\".*\"\"\"")); r.format = m_quotationFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("'''.*'''")); r.format = m_quotationFormat; m_rules.append(r); }
        addLineComment("#");
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("^\\s*@\\w+")); r.format = m_preprocessorFormat; m_rules.append(r); }
    } else if (l == "bash" || l == "sh" || l == "shell") {
        addKeywords({"if","then","else","elif","fi","for","while","do","done","case","esac","in","function","return","exit","echo","export","source","local","set","unset","readonly","shift","trap"}, m_keywordFormat);
        addNumbers();
        addDoubleQuoted();
        addSingleQuoted();
        addLineComment("#");
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("\\$[A-Za-z_?#!][A-Za-z0-9_]*|\\$\\{[^}]+\\}")); r.format = m_preprocessorFormat; m_rules.append(r); }
    } else if (l == "html" || l == "xml") {
        // tags
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("</?\\b[A-Za-z0-9_:-]+")); r.format = m_tagFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("/?>")); r.format = m_tagFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("\\b[A-Za-z_:-]+(?=\\s*=)")); r.format = m_attrFormat; m_rules.append(r); }
        addDoubleQuoted();
        addSingleQuoted();
        m_commentStart = QRegularExpression(QStringLiteral("<!--"));
        m_commentEnd = QRegularExpression(QStringLiteral("-->"));
        m_hasMultiComment = true;
    } else if (l == "css") {
        addKeywords({"color","background","margin","padding","border","font","display","position","width","height","top","left","right","bottom","flex","grid","content","align","justify","overflow","z-index","opacity","transform","transition","animation"}, m_keywordFormat);
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("[.#]?[A-Za-z_][A-Za-z0-9_-]*(?=\\s*\\{)")); r.format = m_classFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("\\b[A-Za-z-]+(?=\\s*:)")); r.format = m_attrFormat; m_rules.append(r); }
        addNumbers();
        addDoubleQuoted();
        addSingleQuoted();
        m_commentStart = QRegularExpression(QStringLiteral("/\\*"));
        m_commentEnd = QRegularExpression(QStringLiteral("\\*/"));
        m_hasMultiComment = true;
    } else if (l == "json") {
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("\"([^\"\\\\]|\\\\.)*\"\\s*(?=:)")); r.format = m_attrFormat; m_rules.append(r); }
        addDoubleQuoted();
        addNumbers();
        addKeywords({"true","false","null"}, m_keywordFormat);
    } else if (l == "markdown" || l == "md") {
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("^#{1,6}\\s.*")); r.format = m_keywordFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("\\*\\*[^*]+\\*\\*|__[^_]+__")); r.format = m_classFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("\\*[^*]+\\*|_[^_]+_")); QTextCharFormat it; it.setFontItalic(true); it.setForeground(QColor(100,100,100)); r.format = it; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("`[^`]+`")); r.format = m_quotationFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("^\\s*[-*+]\\s")); r.format = m_numberFormat; m_rules.append(r); }
    } else if (l == "sql") {
        addKeywords({"SELECT","FROM","WHERE","INSERT","UPDATE","DELETE","CREATE","DROP","TABLE","ALTER","INDEX","JOIN","LEFT","RIGHT","INNER","OUTER","ON","AND","OR","NOT","NULL","INTO","VALUES","SET","ORDER","BY","GROUP","HAVING","LIMIT","OFFSET","AS","DISTINCT","COUNT","SUM","AVG","MIN","MAX","PRIMARY","KEY","FOREIGN","REFERENCES","DEFAULT","UNIQUE"}, m_keywordFormat);
        addNumbers();
        addDoubleQuoted();
        addSingleQuoted();
        addLineComment("--");
    } else if (l == "ini" || l == "conf") {
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("^\\s*\\[.*\\]\\s*$")); r.format = m_keywordFormat; m_rules.append(r); }
        { Rule r; r.pattern = QRegularExpression(QStringLiteral("^\\s*[A-Za-z0-9_.-]+(?=\\s*=)")); r.format = m_attrFormat; m_rules.append(r); }
        addLineComment("#");
        addLineComment(";");
    }
    // "Texto normal" -> no rules
}

void SyntaxHighlighter::highlightBlock(const QString &text) {
    for (const Rule &rule : m_rules) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    // multiline comments
    setCurrentBlockState(0);
    if (!m_hasMultiComment) return;

    int startIndex = 0;
    if (previousBlockState() != 1)
        startIndex = text.indexOf(m_commentStart);

    while (startIndex >= 0) {
        QRegularExpressionMatch endMatch;
        int endIndex = text.indexOf(m_commentEnd, startIndex, &endMatch);
        int commentLength;
        if (endIndex == -1) {
            setCurrentBlockState(1);
            commentLength = text.length() - startIndex;
        } else {
            commentLength = endIndex - startIndex + endMatch.capturedLength();
        }
        setFormat(startIndex, commentLength, m_multiCommentFormat);
        startIndex = text.indexOf(m_commentStart, startIndex + commentLength);
    }
}
