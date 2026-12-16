#include "ScintillaEditor.h"
#include <QFileInfo>
#include <QSet>
#include <algorithm>

using namespace Scintilla;

ScintillaEditor::ScintillaEditor(QWidget *parent) : ScintillaEditBase(parent) {
    setupDefaults();
    // signals
    connect(this, &ScintillaEditBase::savePointChanged, this, [this](bool dirty){
        emit modificationChanged(dirty);
    });
    connect(this, &ScintillaEditBase::updateUi, this, [this](Scintilla::Update){
        emit cursorInfoChanged(currentLine()+1, currentColumn()+1, selectionLength());
    });
}

void ScintillaEditor::setupDefaults() {
    send(SCI_SETCODEPAGE, SC_CP_UTF8);
    send(SCI_SETUNDOCOLLECTION, 1);
    send(SCI_SETTABWIDTH, 4);
    send(SCI_SETINDENT, 4);
    send(SCI_SETUSETABS, 0); // spaces
    send(SCI_SETCARETLINEVISIBLE, 1);
    send(SCI_SETCARETLINEBACK, 0xF4F2E8);
    send(SCI_SETMARGINWIDTHN, 0, 44); // line numbers
    send(SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)"Monospace");
    send(SCI_STYLESETSIZE, STYLE_DEFAULT, 11);
    send(SCI_STYLECLEARALL);
    send(SCI_SETWRAPMODE, SC_WRAP_NONE);
    send(SCI_SETEOLMODE, SC_EOL_LF);
}

QString ScintillaEditor::toPlainText() const {
    int len = (int)send(SCI_GETLENGTH);
    if (len <= 0) return QString();
    std::string buf(len + 1, '\0');
    send(SCI_GETTEXT, len + 1, (sptr_t)buf.data());
    return QString::fromUtf8(buf.c_str());
}

void ScintillaEditor::setPlainText(const QString &text) {
    QByteArray utf8 = text.toUtf8();
    send(SCI_SETTEXT, 0, (sptr_t)utf8.constData());
    send(SCI_EMPTYUNDOBUFFER);
    send(SCI_SETSAVEPOINT);
}

void ScintillaEditor::insertPlainText(const QString &text) {
    QByteArray utf8 = text.toUtf8();
    send(SCI_REPLACESEL, 0, (sptr_t)utf8.constData());
}

bool ScintillaEditor::isModified() const { return send(SCI_GETMODIFY) != 0; }
void ScintillaEditor::setModified(bool m) { if (!m) send(SCI_SETSAVEPOINT); }

void ScintillaEditor::undo() { send(SCI_UNDO); }
void ScintillaEditor::redo() { send(SCI_REDO); }
void ScintillaEditor::cut() { send(SCI_CUT); }
void ScintillaEditor::copy() { send(SCI_COPY); }
void ScintillaEditor::paste() { send(SCI_PASTE); }
void ScintillaEditor::selectAll() { send(SCI_SELECTALL); }

int ScintillaEditor::blockCount() const { return (int)send(SCI_GETLINECOUNT); }
int ScintillaEditor::currentLine() const {
    int pos = (int)send(SCI_GETCURRENTPOS);
    return (int)send(SCI_LINEFROMPOSITION, pos);
}
int ScintillaEditor::currentColumn() const {
    int pos = (int)send(SCI_GETCURRENTPOS);
    return (int)send(SCI_GETCOLUMN, pos);
}
int ScintillaEditor::selectionLength() const {
    return (int)send(SCI_GETSELECTIONEND) - (int)send(SCI_GETSELECTIONSTART);
}

void ScintillaEditor::setFilePath(const QString &path) { m_filePath = QFileInfo(path).absoluteFilePath(); }
QString ScintillaEditor::fileName() const {
    if (m_filePath.isEmpty()) return QStringLiteral("nuevo");
    return QFileInfo(m_filePath).fileName();
}

void ScintillaEditor::setEolMode(EolMode m) {
    m_eol = m;
    int mode = SC_EOL_LF;
    if (m == EolWindows) mode = SC_EOL_CRLF;
    else if (m == EolMac) mode = SC_EOL_CR;
    send(SCI_SETEOLMODE, mode);
    send(SCI_CONVERTEOLS, mode);
}

QString ScintillaEditor::eolName() const {
    switch (m_eol) { case EolWindows: return "Windows (CRLF)"; case EolMac: return "Mac (CR)"; default: return "Unix (LF)"; }
}

void ScintillaEditor::zoomInEditor(int delta) { m_zoomLevel += delta; send(SCI_ZOOMIN); }
void ScintillaEditor::zoomOutEditor(int delta) { m_zoomLevel -= delta; send(SCI_ZOOMOUT); }
void ScintillaEditor::zoomReset() { m_zoomLevel = 0; send(SCI_SETZOOM, 0); }

void ScintillaEditor::setShowWhitespace(bool on) {
    m_showWhitespace = on;
    send(SCI_SETVIEWWS, on ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
    send(SCI_SETVIEWEOL, on ? 1 : 0);
}

void ScintillaEditor::duplicateLine() { send(SCI_SELECTIONDUPLICATE); }
void ScintillaEditor::deleteLine() { send(SCI_LINEDELETE); }
void ScintillaEditor::moveLineUp() { send(SCI_MOVESELECTEDLINESUP); }
void ScintillaEditor::moveLineDown() { send(SCI_MOVESELECTEDLINESDOWN); }

void ScintillaEditor::toggleComment(const QString &prefix) {
    // simple line comment toggle
    int start = (int)send(SCI_GETSELECTIONSTART);
    int end = (int)send(SCI_GETSELECTIONEND);
    int firstLine = (int)send(SCI_LINEFROMPOSITION, start);
    int lastLine = (int)send(SCI_LINEFROMPOSITION, end);
    send(SCI_BEGINUNDOACTION);
    QByteArray pfx = (prefix + " ").toUtf8();
    // check if all commented
    bool all = true;
    for (int l = firstLine; l <= lastLine; ++l) {
        int lineStart = (int)send(SCI_POSITIONFROMLINE, l);
        int lineEnd = (int)send(SCI_GETLINEENDPOSITION, l);
        std::string buf(lineEnd - lineStart + 1, '\0');
        Sci_TextRangeFull tr{}; tr.chrg.cpMin = lineStart; tr.chrg.cpMax = lineEnd; tr.lpstrText = buf.data();
        send(SCI_GETTEXTRANGEFULL, 0, (sptr_t)&tr);
        QString t = QString::fromUtf8(buf.c_str()).trimmed();
        if (!t.startsWith(prefix)) { all = false; break; }
    }
    for (int l = lastLine; l >= firstLine; --l) { // reverse to keep positions stable
        int lineStart = (int)send(SCI_POSITIONFROMLINE, l);
        if (all) {
            int lineEnd = (int)send(SCI_GETLINEENDPOSITION, l);
            std::string buf(lineEnd - lineStart + 1, '\0');
            Sci_TextRangeFull tr{}; tr.chrg.cpMin = lineStart; tr.chrg.cpMax = lineEnd; tr.lpstrText = buf.data();
            send(SCI_GETTEXTRANGEFULL, 0, (sptr_t)&tr);
            QString t = QString::fromUtf8(buf.c_str());
            int idx = t.indexOf(prefix);
            if (idx >= 0) {
                int removeLen = prefix.size();
                if (t.mid(idx + prefix.size(), 1) == " ") removeLen++;
                send(SCI_DELETERANGE, lineStart + idx, removeLen);
            }
        } else {
            send(SCI_INSERTTEXT, lineStart, (sptr_t)pfx.constData());
        }
    }
    send(SCI_ENDUNDOACTION);
}

void ScintillaEditor::indentSelection() { send(SCI_TAB); }
void ScintillaEditor::unindentSelection() { send(SCI_BACKTAB); }
void ScintillaEditor::toUpperCase() { send(SCI_UPPERCASE); }
void ScintillaEditor::toLowerCase() { send(SCI_LOWERCASE); }

static void replaceAllText(ScintillaEditor *ed, const QString &text) {
    QByteArray utf8 = text.toUtf8();
    ed->send(SCI_SETTEXT, 0, (sptr_t)utf8.constData());
}

void ScintillaEditor::trimTrailingSpaces() {
    QStringList lines = toPlainText().split('\n');
    for (QString &l : lines) { while (l.endsWith(' ') || l.endsWith('\t')) l.chop(1); }
    replaceAllText(this, lines.join('\n'));
}
void ScintillaEditor::trimLeadingSpaces() {
    QStringList lines = toPlainText().split('\n');
    for (QString &l : lines) { int i=0; while(i<l.size() && (l[i]==' '||l[i]=='\t')) i++; l = l.mid(i); }
    replaceAllText(this, lines.join('\n'));
}
void ScintillaEditor::removeEmptyLines() {
    QStringList lines = toPlainText().split('\n'); QStringList out; for(const QString &l: lines) if(!l.trimmed().isEmpty()) out<<l; replaceAllText(this,out.join('\n'));
}
void ScintillaEditor::removeDuplicateLines() {
    QStringList lines = toPlainText().split('\n'); QStringList out; QSet<QString> seen; for(const QString &l: lines){ if(seen.contains(l)) continue; seen.insert(l); out<<l;} replaceAllText(this,out.join('\n'));
}
void ScintillaEditor::sortLinesAsc() { QStringList lines = toPlainText().split('\n'); std::sort(lines.begin(), lines.end(), [](const QString &a,const QString &b){return a.toLower()<b.toLower();}); replaceAllText(this,lines.join('\n')); }
void ScintillaEditor::sortLinesDesc() { QStringList lines = toPlainText().split('\n'); std::sort(lines.begin(), lines.end(), [](const QString &a,const QString &b){return a.toLower()>b.toLower();}); replaceAllText(this,lines.join('\n')); }
