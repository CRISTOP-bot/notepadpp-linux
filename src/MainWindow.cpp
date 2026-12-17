#include "MainWindow.h"
#include "TabWidget.h"
#include "Editor.h"
#include "FindReplaceDialog.h"
#include "GoToLineDialog.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QStatusBar>
#include <QLabel>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QSettings>
#include <QApplication>
#include <QStyle>
#include <QFontDialog>
#include <QPrintDialog>
#include <QPrinter>
#include <QDateTime>
#include <QInputDialog>
#include <QFileInfo>
#include <QDir>
#include <QDirIterator>
#include <QTextStream>
#include <QPlainTextEdit>
#include <QDialog>
#include <QPushButton>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QTabBar>
#include <QClipboard>
#include <QDesktopServices>
#include <QUrl>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    m_tabs = new TabWidget(this);
    setCentralWidget(m_tabs);
    setAcceptDrops(true);

    // Status bar
    m_statusPos = new QLabel("Ln 1, Col 1", this);
    m_statusSel = new QLabel("Sel 0", this);
    m_statusLang = new QLabel("Texto normal", this);
    m_statusEnc = new QLabel("UTF-8", this);
    m_statusEol = new QLabel("Unix (LF)", this);
    m_statusZoom = new QLabel("Zoom: 100%", this);
    statusBar()->addPermanentWidget(m_statusPos, 1);
    statusBar()->addPermanentWidget(m_statusSel);
    statusBar()->addPermanentWidget(m_statusLang);
    statusBar()->addPermanentWidget(m_statusEnc);
    statusBar()->addPermanentWidget(m_statusEol);
    statusBar()->addPermanentWidget(m_statusZoom);

    // --- File menu
    QMenu *fileMenu = menuBar()->addMenu("&Archivo");
    fileMenu->addAction("&Nuevo", this, &MainWindow::newFile, QKeySequence::New);
    fileMenu->addAction("&Abrir...", this, &MainWindow::openFileDialog, QKeySequence::Open);
    fileMenu->addAction("&Recargar desde disco", this, &MainWindow::reloadFromDisk, QKeySequence("Ctrl+R"));
    fileMenu->addSeparator();
    fileMenu->addAction("&Guardar", this, &MainWindow::save, QKeySequence::Save);
    fileMenu->addAction("Guardar &como...", this, &MainWindow::saveAs, QKeySequence("Ctrl+Shift+S"));
    fileMenu->addAction("Guardar copia como...", this, &MainWindow::saveCopyAs);
    fileMenu->addAction("Guardar &todo", this, &MainWindow::saveAll, QKeySequence("Ctrl+Alt+S"));
    fileMenu->addSeparator();
    m_recentMenu = fileMenu->addMenu("Archivos recientes");
    fileMenu->addSeparator();
    fileMenu->addAction("&Imprimir...", this, &MainWindow::printFile, QKeySequence::Print);
    fileMenu->addSeparator();
    fileMenu->addAction("&Cerrar pestaña", this, &MainWindow::closeCurrent, QKeySequence::Close);
    fileMenu->addAction("Cerrar todo", this, &MainWindow::closeAll, QKeySequence("Ctrl+Shift+W"));
    fileMenu->addAction("Cerrar otras", this, &MainWindow::closeOthers);
    fileMenu->addSeparator();
    fileMenu->addAction("&Salir", qApp, &QApplication::quit, QKeySequence::Quit);

    // --- Edit menu
    QMenu *editMenu = menuBar()->addMenu("&Editar");
    editMenu->addAction("&Deshacer", this, &MainWindow::undo, QKeySequence::Undo);
    editMenu->addAction("&Rehacer", this, &MainWindow::redo, QKeySequence::Redo);
    editMenu->addSeparator();
    editMenu->addAction("Cor&tar", this, &MainWindow::cut, QKeySequence::Cut);
    editMenu->addAction("&Copiar", this, &MainWindow::copy, QKeySequence::Copy);
    editMenu->addAction("&Pegar", this, &MainWindow::paste, QKeySequence::Paste);
    editMenu->addAction("Seleccionar &todo", this, &MainWindow::selectAll, QKeySequence::SelectAll);
    editMenu->addSeparator();
    editMenu->addAction("Duplicar línea", this, &MainWindow::duplicateCurrentLine, QKeySequence("Ctrl+D"));
    editMenu->addAction("Eliminar línea", this, &MainWindow::deleteCurrentLine, QKeySequence("Ctrl+Shift+K"));
    editMenu->addAction("Mover línea arriba", this, &MainWindow::moveLineUp, QKeySequence("Ctrl+Shift+Up"));
    editMenu->addAction("Mover línea abajo", this, &MainWindow::moveLineDown, QKeySequence("Ctrl+Shift+Down"));
    editMenu->addAction("Comentar/descomentar línea", this, &MainWindow::toggleComment, QKeySequence("Ctrl+/"));
    editMenu->addSeparator();
    editMenu->addAction("Indentar (Tab)", [this](){ if(auto *e=currentEditor()) e->indentSelection(); });
    editMenu->addAction("Desindentar (Shift+Tab)", [this](){ if(auto *e=currentEditor()) e->unindentSelection(); });
    editMenu->addSeparator();
    editMenu->addAction("MAYÚSCULAS", [this](){ if(auto *e=currentEditor()) e->toUpperCase(); }, QKeySequence("Ctrl+Shift+U"));
    editMenu->addAction("minúsculas", [this](){ if(auto *e=currentEditor()) e->toLowerCase(); }, QKeySequence("Ctrl+U"));
    editMenu->addSeparator();
    editMenu->addAction("Quitar espacios al final", [this](){ if(auto *e=currentEditor()) e->trimTrailingSpaces(); });
    editMenu->addAction("Quitar espacios al inicio", [this](){ if(auto *e=currentEditor()) e->trimLeadingSpaces(); });
    editMenu->addAction("Eliminar líneas vacías", [this](){ if(auto *e=currentEditor()) e->removeEmptyLines(); });
    editMenu->addAction("Eliminar líneas duplicadas", [this](){ if(auto *e=currentEditor()) e->removeDuplicateLines(); });
    editMenu->addAction("Ordenar líneas A-Z", [this](){ if(auto *e=currentEditor()) e->sortLinesAsc(); });
    editMenu->addAction("Ordenar líneas Z-A", [this](){ if(auto *e=currentEditor()) e->sortLinesDesc(); });
    editMenu->addSeparator();
    editMenu->addAction("Fecha/hora", [this]() {
        if (auto *e = currentEditor()) e->insertPlainText(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    });

    // --- Search menu
    QMenu *searchMenu = menuBar()->addMenu("&Buscar");
    searchMenu->addAction("&Buscar...", this, &MainWindow::showFind, QKeySequence::Find);
    searchMenu->addAction("Buscar si&guiente", this, &MainWindow::findNext, QKeySequence("F3"));
    searchMenu->addAction("Buscar &anterior", this, &MainWindow::findPrev, QKeySequence("Shift+F3"));
    searchMenu->addAction("&Reemplazar...", this, &MainWindow::showReplace, QKeySequence("Ctrl+H"));
    searchMenu->addSeparator();
    searchMenu->addAction("&Ir a línea...", this, &MainWindow::showGoToLine, QKeySequence("Ctrl+G"));
    searchMenu->addSeparator();
    searchMenu->addAction("Buscar en archivos...", this, &MainWindow::findInFiles, QKeySequence("Ctrl+Shift+F"));

    // --- Macros menu (como Notepad++)
    QMenu *macroMenu = menuBar()->addMenu("&Macros");
    macroMenu->addAction("Iniciar/Detener grabación", [this]() {
        if (auto *e = currentEditor()) {
            if (e->isRecordingMacro()) {
                e->stopMacro();
                statusBar()->showMessage(QString("Macro guardada: %1 pasos").arg(e->macroLength()), 4000);
            } else {
                e->startMacro();
                statusBar()->showMessage("Grabando macro...", 0);
            }
        }
    }, QKeySequence("Ctrl+Shift+R"));
    macroMenu->addAction("Reproducir macro", [this]() {
        if (auto *e = currentEditor()) { e->playMacro(); statusBar()->showMessage("Macro reproducida", 2000); }
    }, QKeySequence("Ctrl+Shift+P"));
    macroMenu->addSeparator();
    macroMenu->addAction("Borrar macro", [this]() {
        if (auto *e = currentEditor()) { e->clearMacro(); statusBar()->showMessage("Macro borrada", 2000); }
    });
    macroMenu->addSeparator();
    macroMenu->addAction("Estado...", [this]() {
        if (auto *e = currentEditor()) {
            QMessageBox::information(this, "Macros",
                QString("Grabando: %1 | Pasos guardados: %2")
                    .arg(e->isRecordingMacro() ? "sí" : "no")
                    .arg(e->macroLength()));
        }
    });

    // --- Format menu
    QMenu *fmtMenu = menuBar()->addMenu("F&ormato");
    fmtMenu->addAction("Convertir EOL a Unix (LF)", [this](){ if(auto *e=currentEditor()){ e->setEolMode(Editor::EolUnix); updateStatus(); } });
    fmtMenu->addAction("Convertir EOL a Windows (CRLF)", [this](){ if(auto *e=currentEditor()){ e->setEolMode(Editor::EolWindows); updateStatus(); } });
    fmtMenu->addAction("Convertir EOL a Mac (CR)", [this](){ if(auto *e=currentEditor()){ e->setEolMode(Editor::EolMac); updateStatus(); } });
    fmtMenu->addSeparator();
    fmtMenu->addAction("Codificar como UTF-8", [this](){ if(auto *e=currentEditor()){ e->setEncodingName("UTF-8"); updateStatus(); } });
    fmtMenu->addAction("Codificar como UTF-8 BOM", [this](){ if(auto *e=currentEditor()){ e->setEncodingName("UTF-8 BOM"); updateStatus(); } });
    fmtMenu->addAction("Codificar como ISO-8859-1", [this](){ if(auto *e=currentEditor()){ e->setEncodingName("ISO-8859-1"); updateStatus(); } });

    // --- View menu
    QMenu *viewMenu = menuBar()->addMenu("&Ver");
    m_actionWordWrap = viewMenu->addAction("Ajuste de línea", this, &MainWindow::toggleWordWrap);
    m_actionWordWrap->setCheckable(true);
    m_actionShowWhitespace = viewMenu->addAction("Mostrar espacios y fines de línea", this, &MainWindow::toggleWhitespace);
    m_actionShowWhitespace->setCheckable(true);
    viewMenu->addSeparator();
    viewMenu->addAction("Acercar (Zoom +)", this, &MainWindow::zoomIn, QKeySequence::ZoomIn);
    viewMenu->addAction("Alejar (Zoom -)", this, &MainWindow::zoomOut, QKeySequence::ZoomOut);
    viewMenu->addAction("Restaurar zoom", this, &MainWindow::zoomReset, QKeySequence("Ctrl+0"));
    viewMenu->addSeparator();
    QMenu *foldMenu = viewMenu->addMenu("Plegado");
    foldMenu->addAction("Plegar todo", [this](){ if(auto*e=currentEditor()) e->foldAll(); }, QKeySequence("Alt+0"));
    foldMenu->addAction("Desplegar todo", [this](){ if(auto*e=currentEditor()) e->unfoldAll(); }, QKeySequence("Alt+Shift+0"));
    for (int lvl = 1; lvl <= 9; ++lvl) {
        foldMenu->addAction(QString("Plegar hasta nivel %1").arg(lvl), [this, lvl](){ if(auto*e=currentEditor()) e->foldLevel(lvl); });
    }
    viewMenu->addSeparator();
    m_actionDark = viewMenu->addAction("Modo oscuro", this, &MainWindow::toggleDarkMode, QKeySequence("Ctrl+Shift+D"));
    m_actionDark->setCheckable(true);
    viewMenu->addSeparator();
    QAction *fullAct = viewMenu->addAction("Pantalla completa", this, &MainWindow::toggleFullScreenMode, QKeySequence("F11"));
    fullAct->setCheckable(true);

    // --- Language menu
    m_langMenu = menuBar()->addMenu("&Lenguaje");
    const QStringList langs = {"Texto normal","C","C++","Python","JavaScript","TypeScript","Java","C#","Go","Rust","PHP","Bash","HTML","XML","CSS","JSON","Markdown","SQL","INI/Conf"};
    for (const QString &l : langs) {
        QAction *a = m_langMenu->addAction(l, [this, l]() { setLanguageForCurrent(l); });
        a->setCheckable(true);
    }

    // --- Settings menu
    QMenu *settingsMenu = menuBar()->addMenu("&Configuración");
    settingsMenu->addAction("Fuente...", [this]() {
        bool ok = false;
        QFont f = QFontDialog::getFont(&ok, QFont("Monospace", 11), this, "Fuente del editor");
        if (ok) {
            for (int i = 0; i < m_tabs->count(); ++i) {
                if (auto *ed = editorAt(i)) {
                    QByteArray fam = f.family().toUtf8();
                    ed->send(SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)fam.constData());
                    ed->send(SCI_STYLESETSIZE, STYLE_DEFAULT, f.pointSize());
                    ed->send(SCI_STYLECLEARALL);
                }
            }
        }
    });
    settingsMenu->addAction("Tamaño de tabulación...", [this]() {
        bool ok = false;
        int v = QInputDialog::getInt(this, "Tabulación", "Espacios por tab:", 4, 1, 16, 1, &ok);
        if (ok) {
            for (int i = 0; i < m_tabs->count(); ++i) {
                if (auto *ed = editorAt(i)) { ed->send(SCI_SETTABWIDTH, v); ed->send(SCI_SETINDENT, v); }
            }
        }
    });

    // --- Help
    QMenu *helpMenu = menuBar()->addMenu("A&yuda");
    helpMenu->addAction("Acerca de Notepad++ Linux", this, &MainWindow::about);
    helpMenu->addAction("Acerca de Qt", this, &MainWindow::aboutQt);

    // Connections
    connect(m_tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    m_tabs->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tabs, &QWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        int idx = m_tabs->tabBar()->tabAt(pos);
        if (idx < 0) return;
        QMenu menu(this);
        menu.addAction("Cerrar", [this, idx](){ m_tabs->setCurrentIndex(idx); closeCurrent(); });
        menu.addAction("Cerrar otras", [this, idx](){ m_tabs->setCurrentIndex(idx); closeOthers(); });
        menu.addAction("Cerrar todo", this, &MainWindow::closeAll);
        menu.addSeparator();
        menu.addAction("Guardar", [this, idx](){ m_tabs->setCurrentIndex(idx); save(); });
        menu.addAction("Guardar como...", [this, idx](){ m_tabs->setCurrentIndex(idx); saveAs(); });
        menu.addSeparator();
        menu.addAction("Copiar ruta del archivo", [this, idx](){
            Editor *ed = editorAt(idx);
            if (ed && !ed->filePath().isEmpty()) QApplication::clipboard()->setText(ed->filePath());
        });
        menu.addAction("Copiar nombre del archivo", [this, idx](){
            Editor *ed = editorAt(idx);
            if (ed) QApplication::clipboard()->setText(ed->fileName());
        });
        menu.addAction("Abrir carpeta contenedora", [this, idx](){
            Editor *ed = editorAt(idx);
            if (ed && !ed->filePath().isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(ed->filePath()).absolutePath()));
        });
        menu.addSeparator();
        menu.addAction("Solo lectura", [this, idx](){
            Editor *ed = editorAt(idx);
            if (ed) ed->setReadOnly(!ed->isReadOnly());
        });
        menu.exec(m_tabs->mapToGlobal(pos));
    });

    connect(m_tabs, &QTabWidget::tabCloseRequested, this, [this](int idx) {
        Editor *ed = editorAt(idx);
        if (!ed) return;
        if (!maybeSave(ed)) return;
        m_tabs->removeTab(idx);
        delete ed;
        if (m_tabs->count() == 0) newTab();
        updateTitle();
    });

    QSettings s;
    m_recentFiles = s.value("recentFiles").toStringList();
    rebuildRecentMenu();
    restoreSession();
    updateTitle();
}

Editor *MainWindow::currentEditor() const { return m_tabs->currentEditor(); }
Editor *MainWindow::editorAt(int index) const { return m_tabs->editorAt(index); }

void MainWindow::newTab() {
    Editor *ed = m_tabs->addEditor("nuevo");
    connect(ed, &Editor::modificationChanged, this, &MainWindow::onModificationChanged);
    connect(ed, &Editor::cursorInfoChanged, this, &MainWindow::onCursorInfoChanged);
    applyHighlighter(ed, "Texto normal");
    if (m_actionDark && m_actionDark->isChecked()) ed->setDarkMode(true);
    updateTabTitle(ed);
    updateStatus();
    updateLanguageMenu();
}

void MainWindow::newFile() { newTab(); updateTitle(); }

void MainWindow::openFileDialog() {
    QStringList paths = QFileDialog::getOpenFileNames(this, "Abrir archivo", QDir::homePath(),
        "Todos los archivos (*);;C/C++ (*.c *.cpp *.h *.hpp);;Python (*.py);;JavaScript (*.js *.ts);;Web (*.html *.css *.json *.xml);;Markdown (*.md);;Texto (*.txt)");
    for (const QString &p : paths) openFile(p);
}

void MainWindow::openFile(const QString &path) {
    QString abs = QFileInfo(path).absoluteFilePath();
    int existing = m_tabs->findByPath(abs);
    if (existing >= 0) { m_tabs->setCurrentIndex(existing); return; }

    // if single empty "nuevo" tab, reuse it
    if (m_tabs->count() == 1) {
        Editor *only = editorAt(0);
        if (only && only->filePath().isEmpty() && !only->isModified() && only->toPlainText().isEmpty()) {
            loadFileIntoEditor(only, abs);
            return;
        }
    }
    Editor *ed = m_tabs->addEditor(QFileInfo(abs).fileName());
    connect(ed, &Editor::modificationChanged, this, &MainWindow::onModificationChanged);
    connect(ed, &Editor::cursorInfoChanged, this, &MainWindow::onCursorInfoChanged);
    loadFileIntoEditor(ed, abs);
}

void MainWindow::loadFileIntoEditor(Editor *ed, const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Abrir", "No se pudo abrir: " + path + "\n" + f.errorString());
        return;
    }
    QByteArray data = f.readAll();
    f.close();

    // Detect EOL
    if (data.contains("\r\n")) ed->setEolMode(Editor::EolWindows);
    else if (data.contains('\r')) ed->setEolMode(Editor::EolMac);
    else ed->setEolMode(Editor::EolUnix);

    // Detect encoding (BOM)
    QString enc = "UTF-8";
    QString text;
    if (data.startsWith("\xef\xbb\xbf")) {
        enc = "UTF-8 BOM";
        text = QString::fromUtf8(data.constData() + 3, data.size() - 3);
    } else if (data.startsWith("\xff\xfe")) {
        enc = "UTF-16 LE BOM";
        text = QString::fromUtf16(reinterpret_cast<const ushort*>(data.constData() + 2), (data.size() - 2) / 2);
    } else if (data.startsWith("\xfe\xff")) {
        enc = "UTF-16 BE BOM";
        text = QString::fromUtf16(reinterpret_cast<const ushort*>(data.constData() + 2), (data.size() - 2) / 2);
    } else {
        // heuristic: if invalid UTF-8, treat as Latin-1
        if (QString::fromUtf8(data).toUtf8() != data && data.contains('\0') == false) {
            enc = "ISO-8859-1";
            text = QString::fromLatin1(data);
        } else {
            text = QString::fromUtf8(data);
        }
    }
    ed->setEncodingName(enc);
    ed->setPlainText(text);
    ed->setFilePath(path);
    ed->setModified(false);
    ed->setModified(false);

    QString lang = detectLanguage(path, text);
    ed->setLanguage(lang);
    applyHighlighter(ed, lang);
    if (m_actionDark && m_actionDark->isChecked()) ed->setDarkMode(true);
    updateTabTitle(ed);
    addRecentFile(path);
    updateTitle();
    updateStatus();
    updateLanguageMenu();
}

QString MainWindow::detectLanguage(const QString &path, const QString & /*content*/) {
    QString ext = QFileInfo(path).suffix().toLower();
    if (ext == "c" || ext == "h") return "C";
    if (ext == "cpp" || ext == "cxx" || ext == "cc" || ext == "hpp" || ext == "hxx") return "C++";
    if (ext == "py") return "Python";
    if (ext == "js" || ext == "mjs" || ext == "jsx") return "JavaScript";
    if (ext == "ts" || ext == "tsx") return "TypeScript";
    if (ext == "java") return "Java";
    if (ext == "cs") return "C#";
    if (ext == "go") return "Go";
    if (ext == "rs") return "Rust";
    if (ext == "php") return "PHP";
    if (ext == "sh" || ext == "bash" || ext == "zsh") return "Bash";
    if (ext == "html" || ext == "htm") return "HTML";
    if (ext == "xml" || ext == "svg" || ext == "ui" || ext == "qrc") return "XML";
    if (ext == "css" || ext == "scss") return "CSS";
    if (ext == "json") return "JSON";
    if (ext == "md" || ext == "markdown") return "Markdown";
    if (ext == "sql") return "SQL";
    if (ext == "ini" || ext == "conf" || ext == "cfg" || ext == "toml") return "INI/Conf";
    if (ext == "txt" || ext.isEmpty()) return "Texto normal";
    // shebang / cmake
    QString base = QFileInfo(path).fileName().toLower();
    if (base == "cmakelists.txt" || ext == "cmake") return "Bash";
    if (base == "makefile") return "Bash";
    return "Texto normal";
}

void MainWindow::applyHighlighter(Editor *ed, const QString &lang) {
    // Motor Scintilla original: el resaltado por Lexilla se cablea en Editor::applyLexer()
    // (por ahora se mantiene el editor Scintilla real; resaltado Lexilla = siguiente paso)
    (void)ed; (void)lang;
}

void MainWindow::reloadFromDisk() {
    Editor *ed = currentEditor();
    if (!ed || ed->filePath().isEmpty()) return;
    if (ed->isModified()) {
        auto r = QMessageBox::question(this, "Recargar", "Hay cambios sin guardar. ¿Recargar desde disco y perderlos?");
        if (r != QMessageBox::Yes) return;
    }
    QString path = ed->filePath();
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Recargar", "No se pudo leer: " + f.errorString());
        return;
    }
    QString text = QString::fromUtf8(f.readAll());
    ed->setPlainText(text);
    ed->setModified(false);
    ed->setModified(false);
    statusBar()->showMessage("Recargado: " + path, 3000);
}

bool MainWindow::saveEditor(Editor *ed) {
    if (!ed) return false;
    if (ed->filePath().isEmpty()) return saveEditorAs(ed);

    QFile f(ed->filePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Guardar", "No se pudo guardar: " + f.errorString());
        return false;
    }
    // Normalize EOL on the text first, then encode
    QString text = ed->toPlainText();
    if (ed->eolMode() == Editor::EolWindows) {
        text.replace("\n", "\r\n");
    } else if (ed->eolMode() == Editor::EolMac) {
        text.replace("\n", "\r");
    }

    QString enc = ed->encodingName();
    QByteArray data;
    if (enc == "ISO-8859-1") {
        data = text.toLatin1();
    } else if (enc == "UTF-16 LE BOM") {
        data.append("\xff\xfe");
        data.append(reinterpret_cast<const char*>(text.utf16()), text.size() * 2);
    } else if (enc == "UTF-16 BE BOM") {
        data.append("\xfe\xff");
        const ushort *u = text.utf16();
        for (int i = 0; i < text.size(); ++i) {
            data.append(char(u[i] >> 8));
            data.append(char(u[i] & 0xff));
        }
    } else if (enc == "UTF-8 BOM") {
        data.append("\xef\xbb\xbf");
        data.append(text.toUtf8());
    } else {
        data = text.toUtf8();
    }
    f.write(data);
    f.close();
    ed->setModified(false);
    ed->setModified(false);
    updateTabTitle(ed);
    addRecentFile(ed->filePath());
    statusBar()->showMessage("Guardado: " + ed->filePath(), 3000);
    return true;
}

bool MainWindow::saveEditorAs(Editor *ed) {
    if (!ed) return false;
    QString path = QFileDialog::getSaveFileName(this, "Guardar como", ed->filePath().isEmpty() ? QDir::homePath() : ed->filePath());
    if (path.isEmpty()) return false;
    ed->setFilePath(path);
    QString lang = detectLanguage(path, ed->toPlainText());
    ed->setLanguage(lang);
    applyHighlighter(ed, lang);
    updateLanguageMenu();
    return saveEditor(ed);
}

void MainWindow::save() { saveEditor(currentEditor()); }
void MainWindow::saveAs() { saveEditorAs(currentEditor()); }
void MainWindow::saveCopyAs() {
    Editor *ed = currentEditor();
    if (!ed) return;
    QString path = QFileDialog::getSaveFileName(this, "Guardar copia como", ed->filePath());
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "Guardar copia", "No se pudo guardar: " + f.errorString());
        return;
    }
    f.write(ed->toPlainText().toUtf8());
    f.close();
    statusBar()->showMessage("Copia guardada: " + path, 3000);
}

void MainWindow::saveAll() {
    for (int i = 0; i < m_tabs->count(); ++i) {
        Editor *ed = editorAt(i);
        if (ed && ed->isModified()) saveEditor(ed);
    }
}

bool MainWindow::maybeSave(Editor *ed) {
    if (!ed || !ed->isModified()) return true;
    auto r = QMessageBox::warning(this, "Notepad++ Linux",
        QString("El documento '%1' fue modificado.\n¿Guardar cambios?").arg(ed->fileName()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    if (r == QMessageBox::Save) return saveEditor(ed);
    if (r == QMessageBox::Cancel) return false;
    return true;
}

void MainWindow::closeCurrent() {
    int idx = m_tabs->currentIndex();
    if (idx < 0) return;
    Editor *ed = editorAt(idx);
    if (!maybeSave(ed)) return;
    m_highlighters.remove(ed);
    m_tabs->removeTab(idx);
    delete ed;
    if (m_tabs->count() == 0) newTab();
    updateTitle();
}

void MainWindow::closeAll() {
    for (int i = m_tabs->count() - 1; i >= 0; --i) {
        m_tabs->setCurrentIndex(i);
        Editor *ed = editorAt(i);
        if (!maybeSave(ed)) return;
        m_tabs->removeTab(i);
        delete ed;
    }
    if (m_tabs->count() == 0) newTab();
    updateTitle();
}

void MainWindow::closeOthers() {
    Editor *cur = currentEditor();
    for (int i = m_tabs->count() - 1; i >= 0; --i) {
        Editor *ed = editorAt(i);
        if (ed == cur) continue;
        m_tabs->setCurrentIndex(i);
        if (!maybeSave(ed)) return;
        m_tabs->removeTab(i);
        delete ed;
    }
    // refocus current
    for (int i = 0; i < m_tabs->count(); ++i) if (editorAt(i) == cur) { m_tabs->setCurrentIndex(i); break; }
    updateTitle();
}

void MainWindow::undo() { if (auto *e = currentEditor()) e->undo(); }
void MainWindow::redo() { if (auto *e = currentEditor()) e->redo(); }
void MainWindow::cut() { if (auto *e = currentEditor()) e->cut(); }
void MainWindow::copy() { if (auto *e = currentEditor()) e->copy(); }
void MainWindow::paste() { if (auto *e = currentEditor()) e->paste(); }
void MainWindow::selectAll() { if (auto *e = currentEditor()) e->selectAll(); }
void MainWindow::duplicateCurrentLine() { if (auto *e = currentEditor()) e->duplicateLine(); }
void MainWindow::deleteCurrentLine() { if (auto *e = currentEditor()) e->deleteLine(); }
void MainWindow::moveLineUp() { if (auto *e = currentEditor()) e->moveLineUp(); }
void MainWindow::moveLineDown() { if (auto *e = currentEditor()) e->moveLineDown(); }
void MainWindow::toggleComment() { if (auto *e = currentEditor()) e->toggleComment("//"); }

void MainWindow::showFind() {
    if (!m_findDialog) m_findDialog = new FindReplaceDialog(currentEditor(), this);
    m_findDialog->setEditor(currentEditor());
    m_findDialog->setFindMode(false);
    m_findDialog->show();
    m_findDialog->raise();
    m_findDialog->activateWindow();
}
void MainWindow::showReplace() { showFind(); }
void MainWindow::findNext() {
    if (!m_findDialog) { showFind(); return; }
    m_findDialog->setEditor(currentEditor());
    // simulate clicking next by calling findNext slot through public trigger
    m_findDialog->show();
    // reuse dialog's findNext via key
    QMetaObject::invokeMethod(m_findDialog, "findNext");
}
void MainWindow::findPrev() {
    if (!m_findDialog) { showFind(); return; }
    m_findDialog->setEditor(currentEditor());
    m_findDialog->show();
    QMetaObject::invokeMethod(m_findDialog, "findPrev");
}

void MainWindow::showGoToLine() {
    if (!m_gotoDialog) m_gotoDialog = new GoToLineDialog(currentEditor(), this);
    m_gotoDialog->setEditor(currentEditor());
    m_gotoDialog->show();
    m_gotoDialog->raise();
    m_gotoDialog->activateWindow();
}

void MainWindow::toggleWordWrap() {
    auto *e = currentEditor(); if (!e) return;
    bool on = m_actionWordWrap->isChecked();
    e->setLineWrap(on);
}
void MainWindow::toggleWhitespace() {
    auto *e = currentEditor(); if (!e) return;
    e->setShowWhitespace(m_actionShowWhitespace->isChecked());
}
void MainWindow::zoomIn() { if (auto *e = currentEditor()) { e->zoomInEditor(); updateStatus(); } }
void MainWindow::zoomOut() { if (auto *e = currentEditor()) { e->zoomOutEditor(); updateStatus(); } }
void MainWindow::zoomReset() { if (auto *e = currentEditor()) { e->zoomReset(); updateStatus(); } }

void MainWindow::toggleDarkMode() {
    const bool dark = m_actionDark->isChecked();
    QPalette pal;
    if (dark) {
        pal.setColor(QPalette::Window, QColor(0x2D,0x2D,0x2D));
        pal.setColor(QPalette::WindowText, QColor(0xD4,0xD4,0xD4));
        pal.setColor(QPalette::Base, QColor(0x1E,0x1E,0x1E));
        pal.setColor(QPalette::AlternateBase, QColor(0x2A,0x2D,0x2E));
        pal.setColor(QPalette::Text, QColor(0xD4,0xD4,0xD4));
        pal.setColor(QPalette::Button, QColor(0x3C,0x3C,0x3C));
        pal.setColor(QPalette::ButtonText, QColor(0xD4,0xD4,0xD4));
        pal.setColor(QPalette::Highlight, QColor(0x26,0x4F,0x78));
        pal.setColor(QPalette::HighlightedText, QColor(0xFFFFFF));
        pal.setColor(QPalette::ToolTipBase, QColor(0x1E,0x1E,0x1E));
        pal.setColor(QPalette::ToolTipText, QColor(0xD4,0xD4,0xD4));
        pal.setColor(QPalette::PlaceholderText, QColor(0x80,0x80,0x80));
    } else {
        pal = QApplication::style()->standardPalette();
    }
    qApp->setPalette(pal);
    statusBar()->setPalette(pal);
    menuBar()->setPalette(pal);
    for (int i = 0; i < m_tabs->count(); ++i) {
        if (auto *ed = editorAt(i)) ed->setDarkMode(dark);
    }
}

void MainWindow::toggleFullScreenMode() {
    if (isFullScreen()) showNormal(); else showFullScreen();
}

void MainWindow::setLanguageForCurrent(const QString &lang) {
    auto *e = currentEditor(); if (!e) return;
    e->setLanguage(lang);
    applyHighlighter(e, lang);
    updateStatus();
    updateLanguageMenu();
}

void MainWindow::onTabChanged(int) {
    updateTitle();
    updateStatus();
    updateLanguageMenu();
    auto *e = currentEditor();
    if (m_findDialog) m_findDialog->setEditor(e);
    if (m_gotoDialog) m_gotoDialog->setEditor(e);
    if (e && m_actionWordWrap) m_actionWordWrap->setChecked(e->lineWrap());
    if (e && m_actionShowWhitespace) m_actionShowWhitespace->setChecked(e->showWhitespace());
}

void MainWindow::onModificationChanged(bool) {
    if (auto *e = qobject_cast<Editor*>(sender())) updateTabTitle(e);
    updateTitle();
}

void MainWindow::onCursorInfoChanged(int line, int col, int sel) {
    m_statusPos->setText(QString("Ln %1, Col %2").arg(line).arg(col));
    m_statusSel->setText(QString("Sel %1").arg(sel));
}

void MainWindow::updateTabTitle(Editor *ed) {
    int idx = m_tabs->indexOf(ed);
    if (idx < 0) return;
    QString name = ed->fileName();
    if (ed->isModified()) name = "*" + name;
    m_tabs->setTabText(idx, name);
    m_tabs->setTabToolTip(idx, ed->filePath().isEmpty() ? name : ed->filePath());
}

void MainWindow::updateTitle() {
    Editor *ed = currentEditor();
    QString name = ed ? ed->fileName() : "nuevo";
    if (ed && ed->isModified()) name = "*" + name;
    QString path = (ed && !ed->filePath().isEmpty()) ? " - " + ed->filePath() : "";
    setWindowTitle(name + path + " - Notepad++ Linux");
}

void MainWindow::updateStatus() {
    Editor *ed = currentEditor();
    if (!ed) return;
    int lines = ed->lineCount();
    int len = ed->textLength();
    m_statusPos->setText(QString("Ln %1/%2, Col %3").arg(ed->currentLine1()).arg(lines).arg(ed->currentCol1()));
    m_statusSel->setText(QString("Sel %1 | Len %2").arg(ed->selectionLength()).arg(len));
    m_statusLang->setText(ed->language());
    m_statusEnc->setText(ed->encodingName());
    m_statusEol->setText(ed->eolName());
    int pct = 100 + ed->zoomLevel() * 10;
    m_statusZoom->setText(QString("Zoom: %1%").arg(pct));
}

void MainWindow::updateLanguageMenu() {
    Editor *ed = currentEditor();
    QString lang = ed ? ed->language() : "Texto normal";
    for (QAction *a : m_langMenu->actions()) {
        a->setChecked(a->text() == lang);
    }
}

void MainWindow::addRecentFile(const QString &path) {
    m_recentFiles.removeAll(path);
    m_recentFiles.prepend(path);
    while (m_recentFiles.size() > 15) m_recentFiles.removeLast();
    QSettings s;
    s.setValue("recentFiles", m_recentFiles);
    rebuildRecentMenu();
}

void MainWindow::rebuildRecentMenu() {
    m_recentMenu->clear();
    for (const QString &p : m_recentFiles) {
        m_recentMenu->addAction(p, [this, p]() { openFile(p); });
    }
    m_recentMenu->addSeparator();
    m_recentMenu->addAction("Limpiar lista", [this]() {
        m_recentFiles.clear();
        QSettings s; s.setValue("recentFiles", m_recentFiles);
        rebuildRecentMenu();
    });
}

void MainWindow::restoreSession() {
    QSettings s;
    QStringList last = s.value("lastSession").toStringList();
    for (const QString &p : last) {
        if (QFileInfo::exists(p)) openFile(p);
    }
}

void MainWindow::persistSession() {
    QStringList paths;
    for (int i = 0; i < m_tabs->count(); ++i) {
        Editor *ed = editorAt(i);
        if (ed && !ed->filePath().isEmpty()) paths << ed->filePath();
    }
    QSettings s;
    s.setValue("lastSession", paths);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    for (int i = 0; i < m_tabs->count(); ++i) {
        Editor *ed = editorAt(i);
        if (ed && ed->isModified()) {
            m_tabs->setCurrentIndex(i);
            if (!maybeSave(ed)) { event->ignore(); return; }
        }
    }
    persistSession();
    event->accept();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *event) {
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) openFile(url.toLocalFile());
    }
}

void MainWindow::printFile() {
    Editor *ed = currentEditor();
    if (!ed) return;
    QPrinter printer;
    QPrintDialog dlg(&printer, this);
    if (dlg.exec() == QDialog::Accepted) {
        QTextDocument doc(ed->toPlainText());
        doc.print(&printer);
    }
}

void MainWindow::findInFiles() {
    bool ok = false;
    QString pattern = QInputDialog::getText(this, "Buscar en archivos", "Texto a buscar:", QLineEdit::Normal, "", &ok);
    if (!ok || pattern.isEmpty()) return;
    QString dir = QFileDialog::getExistingDirectory(this, "Carpeta", QDir::homePath());
    if (dir.isEmpty()) return;
    QStringList filters = {"*.txt","*.c","*.cpp","*.h","*.hpp","*.py","*.js","*.ts","*.html","*.css","*.json","*.xml","*.md","*.sh","*.conf","*.ini","*.rs","*.go","*.java"};
    QDirIterator it(dir, filters, QDir::Files, QDirIterator::Subdirectories);
    QString results;
    int matches = 0;
    int files = 0;
    while (it.hasNext()) {
        QString fp = it.next();
        QFile f(fp);
        if (!f.open(QIODevice::ReadOnly)) continue;
        QTextStream in(&f);
        in.setCodec("UTF-8");
        int lineNo = 0;
        bool fileHad = false;
        while (!in.atEnd()) {
            QString line = in.readLine();
            lineNo++;
            if (line.contains(pattern, Qt::CaseInsensitive)) {
                if (!fileHad) { results += "\n" + fp + "\n"; fileHad = true; files++; }
                results += QString("  %1: %2\n").arg(lineNo).arg(line.trimmed().left(200));
                matches++;
                if (matches > 500) { results += "\n... (truncado en 500 coincidencias)\n"; goto done; }
            }
        }
    }
    done:
    if (matches == 0) results = "Sin coincidencias.";
    else results = QString("Coincidencias: %1 en %2 archivos\n").arg(matches).arg(files) + results;

    QDialog dlg(this);
    dlg.setWindowTitle("Buscar en archivos - resultados");
    dlg.resize(800, 500);
    QVBoxLayout *v = new QVBoxLayout(&dlg);
    QPlainTextEdit *out = new QPlainTextEdit(&dlg);
    out->setReadOnly(true);
    out->setPlainText(results);
    out->setFont(QFont("Monospace", 10));
    v->addWidget(out);
    QPushButton *closeBtn = new QPushButton("Cerrar", &dlg);
    v->addWidget(closeBtn);
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec();
}

void MainWindow::about() {
    QMessageBox::about(this, "Acerca de Notepad++ Linux",
        "<h3>Notepad++ Linux</h3>"
        "<p>Port de Notepad++ a Linux (Qt5), creado a partir del código fuente de "
        "<a href='https://github.com/notepad-plus-plus/notepad-plus-plus'>notepad-plus-plus</a>.</p>"
        "<p><b>Versión:</b> 0.1.0<br>"
        "<b>Motor de editor:</b> Qt5 QPlainTextEdit + resaltado propio<br>"
        "<b>Origen:</b> clone de notepad-plus-plus (GPLv3)</p>"
        "<p>Incluye: pestañas, abrir/guardar, buscar/reemplazar, ir a línea, "
        "resaltado de sintaxis (C/C++/Python/JS/TS/Java/Go/Rust/Bash/HTML/CSS/JSON/Markdown/SQL/INI), "
        "zoom, ajuste de línea, mostrar espacios, duplicar/mover líneas, comentar, "
        "archivos recientes, sesión, impresión, arrastrar y soltar.</p>"
        "<p>Limitaciones respecto al Notepad++ original: no usa Scintilla, no tiene "
        "sistema de plugins Win32, macros, ni todas las funciones avanzadas. "
        "Es una base funcional y extensible en Linux.</p>");
}

void MainWindow::aboutQt() {
    QMessageBox::aboutQt(this);
}
