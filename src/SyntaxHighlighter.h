#pragma once
#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QVector>

class SyntaxHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit SyntaxHighlighter(QTextDocument *parent = nullptr);
    void setLanguage(const QString &lang);
    QString language() const { return m_lang; }

protected:
    void highlightBlock(const QString &text) override;

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };
    QVector<Rule> m_rules;

    // multiline comment state
    QRegularExpression m_commentStart;
    QRegularExpression m_commentEnd;
    QTextCharFormat m_multiCommentFormat;
    bool m_hasMultiComment = false;

    QString m_lang;
    QTextCharFormat m_keywordFormat;
    QTextCharFormat m_classFormat;
    QTextCharFormat m_singleLineCommentFormat;
    QTextCharFormat m_quotationFormat;
    QTextCharFormat m_functionFormat;
    QTextCharFormat m_numberFormat;
    QTextCharFormat m_preprocessorFormat;
    QTextCharFormat m_tagFormat;
    QTextCharFormat m_attrFormat;
    QTextCharFormat m_valueFormat;

    void buildRules();
    void clearRules();
    void addKeywords(const QStringList &words, const QTextCharFormat &fmt);
};
