#pragma once
#include <QWidget>
#include <QString>
#include <QFileInfo>
#include <QVector>
#include <QByteArray>
#include "ScintillaEditBase.h"
#include "Scintilla.h"

class Editor : public ScintillaEditBase {
    Q_OBJECT
public:
    explicit Editor(QWidget *parent = nullptr);

    void setFilePath(const QString &path);
    QString filePath() const { return m_filePath; }
    QString fileName() const;
    bool isModified() const;
    void setModified(bool m);
    void setLanguage(const QString &lang) { m_language = lang; applyLexer(); }
    QString language() const { return m_language; }

    enum EolMode { EolUnix, EolWindows, EolMac };
    void setEolMode(EolMode m);
    EolMode eolMode() const { return m_eol; }
    QString eolName() const;
    void setEncodingName(const QString &enc) { m_encoding = enc; }
    QString encodingName() const { return m_encoding; }

    QString toPlainText() const;
    void setPlainText(const QString &text);
    void insertPlainText(const QString &text);

    int currentLine1() const;
    int currentCol1() const;
    int selectionLength() const;
    int lineCount() const;
    int textLength() const;
    int blockCount() const { return lineCount(); }

    void gotoLine(int line1);
    bool findText(const QString &needle, bool forward, bool caseSensitive, bool wholeWord, bool wrap);
    void replaceSelection(const QString &text);
    QString selectedText() const;
    int countMatches(const QString &needle, bool caseSensitive, bool wholeWord);

    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void selectAll();

    void zoomInEditor(int delta = 1);
    void zoomOutEditor(int delta = 1);
    void zoomReset();
    int zoomLevel() const { return m_zoomLevel; }

    void setShowWhitespace(bool on);
    bool showWhitespace() const { return m_showWhitespace; }

    void duplicateLine();
    void deleteLine();
    void moveLineUp();
    void moveLineDown();
    void toggleComment(const QString &prefix = "//");
    void indentSelection();
    void unindentSelection();
    void toUpperCase();
    void toLowerCase();
    void trimTrailingSpaces();
    void trimLeadingSpaces();
    void removeEmptyLines();
    void sortLinesAsc();
    void sortLinesDesc();
    void removeDuplicateLines();

    void setLineWrap(bool on);
    bool lineWrap() const { return m_wrap; }
    void setLineWrapMode(int mode) { setLineWrap(mode != 0); }
    int lineWrapMode() const { return m_wrap ? 1 : 0; }
    void zoomIn(int d=1){zoomInEditor(d);} void zoomOut(int d=1){zoomOutEditor(d);}
    void setTabStopDistance(qreal) {}

    // minimal compat shims used by MainWindow
    struct DummyDoc { void setModified(bool){} };
    DummyDoc* document() { static DummyDoc d; return &d; }
    struct CursorShim {
        int line=1,col=1,sel=0; int anchor=0; int pos=0;
        int blockNumber() const { return line-1; }
        int positionInBlock() const { return col-1; }
        int selectionStart() const { return anchor<pos?anchor:pos; }
        int selectionEnd() const { return anchor>pos?anchor:pos; }
        bool hasSelection() const { return anchor!=pos; }
        QString selectedText() const { return {}; }
    };
    CursorShim textCursor() const { CursorShim c; c.line=currentLine1(); c.col=currentCol1(); c.sel=selectionLength(); return c; }
    void setTextCursor(const CursorShim&) {}

    void setReadOnlyMode(bool on);
    void setReadOnly(bool on){ setReadOnlyMode(on); }
    void setDarkMode(bool on);
    void foldAll();
    void unfoldAll();
    void foldLevel(int level);

    // Macros (como Notepad++)
    void startMacro();
    void stopMacro();
    void playMacro();
    void clearMacro();
    bool isRecordingMacro() const { return m_recording; }
    bool hasMacro() const { return !m_macro.isEmpty(); }
    int macroLength() const { return m_macro.size(); }
    bool darkMode() const { return m_dark; }
    bool isReadOnly() const { return send(SCI_GETREADONLY) != 0; }

signals:
    void modificationChanged(bool modified);
    void cursorInfoChanged(int line, int col, int sel);

private:
    void setupDefaults();
    void applyLexer();
    struct MacroStep { unsigned int msg; sptr_t wparam; sptr_t lparam; QByteArray text; };
    QVector<MacroStep> m_macro;
    bool m_recording = false;
    void onMacroRecord(unsigned int msg, sptr_t wparam, sptr_t lparam);
    QString m_filePath;
    QString m_language = "Texto normal";
    QString m_encoding = "UTF-8";
    EolMode m_eol = EolUnix;
    int m_zoomLevel = 0;
    bool m_showWhitespace = false;
    bool m_wrap = false;
    bool m_dark = false;
};
