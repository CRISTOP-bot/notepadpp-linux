#pragma once
#include <QMainWindow>
#include <QMap>
class TabWidget;
class Editor;
class FindReplaceDialog;
class GoToLineDialog;
class SyntaxHighlighter;
class QLabel;
class QAction;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    void openFile(const QString &path);
    void newTab();

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void newFile();
    void openFileDialog();
    void reloadFromDisk();
    void save();
    void saveAs();
    void saveAll();
    void saveCopyAs();
    void closeCurrent();
    void closeAll();
    void closeOthers();

    void undo();
    void redo();
    void cut();
    void copy();
    void paste();
    void selectAll();
    void duplicateCurrentLine();
    void deleteCurrentLine();
    void moveLineUp();
    void moveLineDown();
    void toggleComment();

    void showFind();
    void showReplace();
    void showGoToLine();
    void findNext();
    void findPrev();

    void toggleWordWrap();
    void toggleWhitespace();
    void zoomIn();
    void zoomOut();
    void zoomReset();
    void toggleFullScreenMode();
    void toggleDarkMode();

    void setLanguageForCurrent(const QString &lang);

    void onTabChanged(int index);
    void onModificationChanged(bool modified);
    void onCursorInfoChanged(int line, int col, int sel);
    void updateTitle();
    void updateStatus();
    void updateLanguageMenu();
    void about();
    void aboutQt();

    void printFile();
    void findInFiles();

private:
    Editor *currentEditor() const;
    Editor *editorAt(int index) const;
    bool maybeSave(Editor *ed);
    bool saveEditor(Editor *ed);
    bool saveEditorAs(Editor *ed);
    void loadFileIntoEditor(Editor *ed, const QString &path);
    QString detectLanguage(const QString &path, const QString &content);
    void applyHighlighter(Editor *ed, const QString &lang);
    void updateTabTitle(Editor *ed);
    void addRecentFile(const QString &path);
    void rebuildRecentMenu();
    void restoreSession();
    void persistSession();

    TabWidget *m_tabs;
    FindReplaceDialog *m_findDialog = nullptr;
    GoToLineDialog *m_gotoDialog = nullptr;

    QLabel *m_statusPos;
    QLabel *m_statusSel;
    QLabel *m_statusLang;
    QLabel *m_statusEnc;
    QLabel *m_statusEol;
    QLabel *m_statusZoom;

    QMenu *m_recentMenu = nullptr;
    QMenu *m_langMenu = nullptr;
    QStringList m_recentFiles;
    QMap<Editor*, SyntaxHighlighter*> m_highlighters;

    QAction *m_actionWordWrap = nullptr;
    QAction *m_actionShowWhitespace = nullptr;
    QAction *m_actionDark = nullptr;
};
