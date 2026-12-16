#pragma once
#include <QWidget>
#include <QString>
#include <QFileInfo>
#include "ScintillaEditBase.h"
#include "Scintilla.h"

class ScintillaEditor : public ScintillaEditBase {
    Q_OBJECT
public:
    explicit ScintillaEditor(QWidget *parent = nullptr);

    // compat API (subset of QPlainTextEdit used by our app)
    QString toPlainText() const;
    void setPlainText(const QString &text);
    void insertPlainText(const QString &text);
    bool isModified() const;
    void setModified(bool m);
    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void selectAll();
    int blockCount() const;
    int currentLine() const;      // 0-based
    int currentColumn() const;    // 0-based
    int selectionLength() const;

    void setFilePath(const QString &path);
    QString filePath() const { return m_filePath; }
    QString fileName() const;
    void setLanguage(const QString &lang) { m_language = lang; }
    QString language() const { return m_language; }

    enum EolMode { EolUnix, EolWindows, EolMac };
    void setEolMode(EolMode m);
    EolMode eolMode() const { return m_eol; }
    QString eolName() const;
    void setEncodingName(const QString &enc) { m_encoding = enc; }
    QString encodingName() const { return m_encoding; }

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

signals:
    void modificationChanged(bool modified);
    void cursorInfoChanged(int line, int col, int sel);

private:
    void setupDefaults();
    QString m_filePath;
    QString m_language = "Texto normal";
    QString m_encoding = "UTF-8";
    EolMode m_eol = EolUnix;
    int m_zoomLevel = 0;
    bool m_showWhitespace = false;
};
