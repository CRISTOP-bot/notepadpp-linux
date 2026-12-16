#pragma once
#include <QDialog>
class QLineEdit;
class QCheckBox;
class Editor;

class FindReplaceDialog : public QDialog {
    Q_OBJECT
public:
    explicit FindReplaceDialog(Editor *editor, QWidget *parent = nullptr);
    void setEditor(Editor *editor);
    void setFindMode(bool replace);

private slots:
    void findNext();
    void findPrev();
    void replaceOne();
    void replaceAll();
    void countOccurrences();

private:
    bool doFind(bool forward);
    Editor *m_editor = nullptr;
    QLineEdit *m_findEdit;
    QLineEdit *m_replaceEdit;
    QCheckBox *m_caseSensitive;
    QCheckBox *m_wholeWord;
    QCheckBox *m_wrapAround;
    QWidget *m_replaceRow;
    QWidget *m_replaceRow2;
};
