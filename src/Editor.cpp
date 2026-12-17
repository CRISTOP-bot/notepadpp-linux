#include "Editor.h"
#include <QFileInfo>
#include <QSet>
#include <algorithm>

#ifdef USE_LEXILLA
#include "ILexer.h"
#include "SciLexer.h"
extern "C" Scintilla::ILexer5 * CreateLexer(const char *name);
#endif

using namespace Scintilla;

Editor::Editor(QWidget *parent) : ScintillaEditBase(parent) {
    setupDefaults();
    connect(this, &ScintillaEditBase::savePointChanged, this, [this](bool dirty){
        emit modificationChanged(dirty);
    });
    connect(this, &ScintillaEditBase::updateUi, this, [this](Scintilla::Update){
        emit cursorInfoChanged(currentLine1(), currentCol1(), selectionLength());
    });
    connect(this, &ScintillaEditBase::macroRecord, this,
            [this](Scintilla::Message m, Scintilla::uptr_t w, Scintilla::sptr_t l){
                if (m_recording) onMacroRecord((unsigned int)m, (sptr_t)w, (sptr_t)l);
            });
}

void Editor::setupDefaults() {
    send(SCI_SETCODEPAGE, SC_CP_UTF8);
    send(SCI_SETUNDOCOLLECTION, 1);
    send(SCI_SETTABWIDTH, 4);
    send(SCI_SETINDENT, 4);
    send(SCI_SETUSETABS, 0);
    send(SCI_SETCARETLINEVISIBLE, 1);
    send(SCI_SETCARETLINEBACK, 0xF4F2E8);
    // line numbers margin
    send(SCI_SETMARGINWIDTHN, 0, 50);
    send(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    // folding margin
    send(SCI_SETMARGINWIDTHN, 2, 14);
    send(SCI_SETMARGINTYPEN, 2, SC_MARGIN_SYMBOL);
    send(SCI_SETMARGINMASKN, 2, SC_MASK_FOLDERS);
    send(SCI_SETMARGINSENSITIVEN, 2, 1);
    send(SCI_SETPROPERTY, (uptr_t)"fold", (sptr_t)"1");
    send(SCI_SETPROPERTY, (uptr_t)"fold.compact", (sptr_t)"1");
    send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS);
    send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS);
    send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE);
    send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER);
    send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED);
    send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED);
    send(SCI_MARKERDEFINE, SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER);
    send(SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE);

    send(SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)"Monospace");
    send(SCI_STYLESETSIZE, STYLE_DEFAULT, 11);
    send(SCI_STYLECLEARALL);
    send(SCI_SETWRAPMODE, SC_WRAP_NONE);
    send(SCI_SETEOLMODE, SC_EOL_LF);
    send(SCI_SETMULTIPLESELECTION, 1);
    send(SCI_SETADDITIONALSELECTIONTYPING, 1);
}

static const char* lexerNameFor(const QString &lang) {
    QString l = lang.toLower();
    if (l=="c"||l=="c++"||l=="cpp"||l=="c/c++"||l=="java"||l=="c#"||l=="cs"||l=="javascript"||l=="js"||l=="typescript"||l=="ts"||l=="go"||l=="rust"||l=="json"||l=="kotlin"||l=="swift") return "cpp";
    if (l=="python"||l=="py") return "python";
    if (l=="bash"||l=="sh"||l=="shell"||l=="makefile") return "bash";
    if (l=="html") return "html";
    if (l=="xml") return "xml";
    if (l=="css") return "css";
    if (l=="markdown"||l=="md") return "markdown";
    if (l=="sql") return "sql";
    if (l=="ini/conf"||l=="ini"||l=="conf"||l=="properties"||l=="toml") return "props";
    if (l=="php") return "phpscript";
    if (l=="lua") return "lua";
    if (l=="perl") return "perl";
    if (l=="ruby"||l=="rb") return "ruby";
    if (l=="yaml"||l=="yml") return "yaml";
    if (l=="diff"||l=="patch") return "diff";
    if (l=="batch"||l=="bat") return "batch";
    if (l=="pascal") return "pascal";
    if (l=="fortran") return "fortran";
    if (l=="cmake") return "cmake";
    return nullptr;
}

static const char* keywordsFor(const QString &lang) {
    QString l = lang.toLower();
    if (l=="c"||l=="c++"||l=="cpp"||l=="c/c++") return "alignas alignof and and_eq asm auto bitand bitor bool break case catch char char8_t char16_t char32_t class compl concept const consteval constexpr constinit const_cast continue co_await co_return co_yield decltype default delete do double dynamic_cast else enum explicit export extern false final float for friend goto if inline int long mutable namespace new noexcept not not_eq nullptr operator or or_eq override private protected public register reinterpret_cast requires return short signed sizeof static static_assert static_cast struct switch template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq include define ifdef ifndef endif pragma";
    if (l=="python"||l=="py") return "def class if elif else for while try except finally with as import from return yield raise pass break continue and or not in is None True False lambda global nonlocal async await self match case type";
    if (l=="javascript"||l=="js"||l=="typescript"||l=="ts") return "function var let const if else for while do switch case break continue return class extends new try catch throw import export default from async await yield true false null undefined this typeof instanceof of in delete void super static get set";
    if (l=="java") return "public private protected static final abstract class interface extends implements new return if else for while do switch case break continue try catch throw throws import package void int boolean double float long char short byte true false null this super synchronized volatile transient native instanceof enum assert record sealed permits";
    if (l=="c#"||l=="cs") return "abstract as base bool break byte case catch char checked class const continue decimal default delegate do double else enum event explicit extern false finally fixed float for foreach goto if implicit in int interface internal is lock long namespace new null object operator out override params private protected public readonly ref return sbyte sealed short sizeof stackalloc static string struct switch this throw true try typeof uint ulong unchecked unsafe ushort using var virtual void volatile while async await record";
    if (l=="go") return "func package import return var const type struct interface if else for range switch case break continue go defer chan map select default fallthrough goto";
    if (l=="rust") return "fn let mut pub mod use impl trait struct enum if else for while loop match return break continue self Self crate super as in where move ref async await dyn unsafe extern static const type";
    if (l=="bash"||l=="sh"||l=="shell"||l=="makefile") return "if then else elif fi for while do done case esac in function return exit echo export source local set unset readonly shift trap select until";
    if (l=="sql") return "select from where insert update delete create drop table alter index join left right inner outer on and or not null into values set order by group having limit as distinct count sum avg min max primary key foreign references default unique exists between like in is union all";
    if (l=="lua") return "and break do else elseif end false for function goto if in local nil not or repeat return then true until while";
    if (l=="ruby"||l=="rb") return "def end class module if elsif else unless while until for do begin rescue ensure raise return yield break next redo retry self super nil true false and or not in then when case require include extend attr_reader attr_writer attr_accessor";
    if (l=="perl") return "my our use sub if elsif else unless while until for foreach do return next last redo goto die warn print say package require";
    if (l=="php") return "function class public private protected static const if else elseif for while foreach do switch case break continue return try catch throw new echo print include require namespace use trait extends implements true false null";
    return "";
}

void Editor::setDarkMode(bool on) {
    m_dark = on;
    applyLexer();
}

void Editor::applyLexer() {
#ifdef USE_LEXILLA
    // base palette
    const int fg   = m_dark ? 0xD4D4D4 : 0x000000;
    const int bg   = m_dark ? 0x1E1E1E : 0xFFFFFF;
    const int kw   = m_dark ? 0x569CD6 : 0xC80000;
    const int num  = m_dark ? 0xB5CEA8 : 0x09885a;
    const int str  = m_dark ? 0xCE9178 : 0x1515A3;
    const int com  = m_dark ? 0x6A9955 : 0x008000;
    const int pre  = m_dark ? 0xC586C0 : 0x004080;
    const int cls  = m_dark ? 0x4EC9B0 : 0x267F99;
    const int defn = m_dark ? 0xDCDCAA : 0x795E26;
    const int attr = m_dark ? 0x9CDCFE : 0xFF0000;

    send(SCI_STYLESETFORE, STYLE_DEFAULT, fg);
    send(SCI_STYLESETBACK, STYLE_DEFAULT, bg);
    send(SCI_STYLESETFORE, STYLE_LINENUMBER, m_dark ? 0x858585 : 0x808080);
    send(SCI_STYLESETBACK, STYLE_LINENUMBER, bg);
    send(SCI_SETCARETLINEBACK, m_dark ? 0x2A2D2E : 0xF4F2E8);
    send(SCI_STYLESETFORE, STYLE_BRACELIGHT, m_dark ? 0xFFFF00 : 0x0000FF);
    send(SCI_STYLESETFORE, STYLE_BRACEBAD, 0xFF0000);
    send(SCI_SETSELBACK, 1, m_dark ? 0x264F78 : 0x316AC5);
    send(SCI_STYLECLEARALL);
    const char *lexName = lexerNameFor(m_language);
    if (!lexName) {
        send(SCI_SETILEXER, 0, (sptr_t)nullptr);
        send(SCI_STYLECLEARALL);
        return;
    }
    Scintilla::ILexer5 *lexer = CreateLexer(lexName);
    if (!lexer) {
        send(SCI_SETILEXER, 0, (sptr_t)nullptr);
        send(SCI_STYLECLEARALL);
        return;
    }
    send(SCI_SETILEXER, 0, (sptr_t)lexer);
    // keywords
    send(SCI_SETKEYWORDS, 0, (sptr_t)keywordsFor(m_language));

    // basic styles (common Scintilla style numbers for cpp/python/html etc.)
    send(SCI_STYLESETFORE, SCE_C_COMMENT, com);
    send(SCI_STYLESETFORE, SCE_C_COMMENTLINE, com);
    send(SCI_STYLESETFORE, SCE_C_COMMENTDOC, com);
    send(SCI_STYLESETFORE, SCE_C_NUMBER, num);
    send(SCI_STYLESETFORE, SCE_C_WORD, kw);
    send(SCI_STYLESETBOLD, SCE_C_WORD, 1);
    send(SCI_STYLESETFORE, SCE_C_STRING, str);
    send(SCI_STYLESETFORE, SCE_C_CHARACTER, str);
    send(SCI_STYLESETFORE, SCE_C_PREPROCESSOR, pre);
    send(SCI_STYLESETFORE, SCE_C_OPERATOR, fg);
    send(SCI_STYLESETFORE, SCE_C_IDENTIFIER, fg);
    // python
    send(SCI_STYLESETFORE, SCE_P_COMMENTLINE, com);
    send(SCI_STYLESETFORE, SCE_P_NUMBER, num);
    send(SCI_STYLESETFORE, SCE_P_STRING, str);
    send(SCI_STYLESETFORE, SCE_P_CHARACTER, str);
    send(SCI_STYLESETFORE, SCE_P_WORD, kw);
    send(SCI_STYLESETBOLD, SCE_P_WORD, 1);
    send(SCI_STYLESETFORE, SCE_P_DEFNAME, defn);
    send(SCI_STYLESETFORE, SCE_P_CLASSNAME, cls);
    // html/xml
    send(SCI_STYLESETFORE, SCE_H_TAG, kw);
    send(SCI_STYLESETFORE, SCE_H_TAGUNKNOWN, kw);
    send(SCI_STYLESETFORE, SCE_H_ATTRIBUTE, attr);
    send(SCI_STYLESETFORE, SCE_H_DOUBLESTRING, str);
    send(SCI_STYLESETFORE, SCE_H_SINGLESTRING, str);
    send(SCI_STYLESETFORE, SCE_H_COMMENT, com);
    // bash
    send(SCI_STYLESETFORE, SCE_SH_COMMENTLINE, com);
    send(SCI_STYLESETFORE, SCE_SH_NUMBER, num);
    send(SCI_STYLESETFORE, SCE_SH_STRING, str);
    send(SCI_STYLESETFORE, SCE_SH_WORD, kw);
    send(SCI_STYLESETBOLD, SCE_SH_WORD, 1);

    // lua
    send(SCI_STYLESETFORE, SCE_LUA_COMMENTLINE, com);
    send(SCI_STYLESETFORE, SCE_LUA_NUMBER, num);
    send(SCI_STYLESETFORE, SCE_LUA_WORD, kw); send(SCI_STYLESETBOLD, SCE_LUA_WORD, 1);
    send(SCI_STYLESETFORE, SCE_LUA_STRING, str);
    // ruby
    send(SCI_STYLESETFORE, SCE_RB_COMMENTLINE, com);
    send(SCI_STYLESETFORE, SCE_RB_NUMBER, num);
    send(SCI_STYLESETFORE, SCE_RB_WORD, kw); send(SCI_STYLESETBOLD, SCE_RB_WORD, 1);
    send(SCI_STYLESETFORE, SCE_RB_STRING, str);
    send(SCI_STYLESETFORE, SCE_RB_DEFNAME, defn);
    send(SCI_STYLESETFORE, SCE_RB_CLASSNAME, cls);
    // perl
    send(SCI_STYLESETFORE, SCE_PL_COMMENTLINE, com);
    send(SCI_STYLESETFORE, SCE_PL_NUMBER, num);
    send(SCI_STYLESETFORE, SCE_PL_WORD, kw); send(SCI_STYLESETBOLD, SCE_PL_WORD, 1);
    send(SCI_STYLESETFORE, SCE_PL_STRING, str);
    // yaml
    send(SCI_STYLESETFORE, SCE_YAML_COMMENT, com);
    send(SCI_STYLESETFORE, SCE_YAML_IDENTIFIER, kw);
    send(SCI_STYLESETFORE, SCE_YAML_NUMBER, num);
    send(SCI_STYLESETFORE, SCE_YAML_TEXT, str);
    // diff
    send(SCI_STYLESETFORE, SCE_DIFF_COMMENT, com);
    send(SCI_STYLESETFORE, SCE_DIFF_COMMAND, kw);
    send(SCI_STYLESETFORE, SCE_DIFF_HEADER, attr);
    send(SCI_STYLESETFORE, SCE_DIFF_ADDED, com);
    send(SCI_STYLESETFORE, SCE_DIFF_DELETED, attr);
    // props/ini
    send(SCI_STYLESETFORE, SCE_PROPS_COMMENT, com);
    send(SCI_STYLESETFORE, SCE_PROPS_SECTION, kw); send(SCI_STYLESETBOLD, SCE_PROPS_SECTION, 1);
    send(SCI_STYLESETFORE, SCE_PROPS_ASSIGNMENT, fg);
    send(SCI_STYLESETFORE, SCE_PROPS_DEFVAL, str);
    // batch
    send(SCI_STYLESETFORE, SCE_BAT_COMMENT, com);
    send(SCI_STYLESETFORE, SCE_BAT_WORD, kw); send(SCI_STYLESETBOLD, SCE_BAT_WORD, 1);
    send(SCI_STYLESETFORE, SCE_BAT_LABEL, attr);
    // cmake
    send(SCI_STYLESETFORE, SCE_CMAKE_COMMENT, com);
    send(SCI_STYLESETFORE, SCE_CMAKE_COMMANDS, kw); send(SCI_STYLESETBOLD, SCE_CMAKE_COMMANDS, 1);
    send(SCI_STYLESETFORE, SCE_CMAKE_STRINGDQ, str);

    send(SCI_COLOURISE, 0, -1);
#else
    send(SCI_SETILEXER, 0, (sptr_t)nullptr);
    send(SCI_STYLECLEARALL);
#endif
}

void Editor::setFilePath(const QString &path) { m_filePath = QFileInfo(path).absoluteFilePath(); }
QString Editor::fileName() const { return m_filePath.isEmpty() ? QStringLiteral("nuevo") : QFileInfo(m_filePath).fileName(); }

bool Editor::isModified() const { return send(SCI_GETMODIFY) != 0; }
void Editor::setModified(bool m) { if (!m) send(SCI_SETSAVEPOINT); }

QString Editor::toPlainText() const {
    int len = (int)send(SCI_GETLENGTH);
    if (len <= 0) return QString();
    std::string buf(len + 1, '\0');
    send(SCI_GETTEXT, len + 1, (sptr_t)buf.data());
    return QString::fromUtf8(buf.c_str());
}
void Editor::setPlainText(const QString &text) {
    QByteArray utf8 = text.toUtf8();
    send(SCI_SETTEXT, 0, (sptr_t)utf8.constData());
    send(SCI_EMPTYUNDOBUFFER);
    send(SCI_SETSAVEPOINT);
}
void Editor::insertPlainText(const QString &text) {
    QByteArray utf8 = text.toUtf8();
    send(SCI_REPLACESEL, 0, (sptr_t)utf8.constData());
}

int Editor::currentLine1() const { int pos=(int)send(SCI_GETCURRENTPOS); return (int)send(SCI_LINEFROMPOSITION,pos)+1; }
int Editor::currentCol1() const { int pos=(int)send(SCI_GETCURRENTPOS); return (int)send(SCI_GETCOLUMN,pos)+1; }
int Editor::selectionLength() const { return std::abs((int)send(SCI_GETSELECTIONEND) - (int)send(SCI_GETSELECTIONSTART)); }
int Editor::lineCount() const { return (int)send(SCI_GETLINECOUNT); }
int Editor::textLength() const { return (int)send(SCI_GETLENGTH); }

void Editor::gotoLine(int line1) {
    int pos = (int)send(SCI_POSITIONFROMLINE, line1 - 1);
    send(SCI_GOTOPOS, pos);
    send(SCI_SCROLLCARET);
}

bool Editor::findText(const QString &needle, bool forward, bool caseSensitive, bool wholeWord, bool wrap) {
    QByteArray n = needle.toUtf8();
    int flags = 0;
    if (caseSensitive) flags |= SCFIND_MATCHCASE;
    if (wholeWord) flags |= SCFIND_WHOLEWORD;
    int start = (int)send(SCI_GETSELECTIONEND);
    int end = (int)send(SCI_GETLENGTH);
    if (!forward) { start = (int)send(SCI_GETSELECTIONSTART) - 1; end = 0; }
    send(SCI_SETTARGETRANGE, start, end);
    send(SCI_SETSEARCHFLAGS, flags);
    int pos = (int)send(SCI_SEARCHINTARGET, n.size(), (sptr_t)n.constData());
    if (pos == -1 && wrap) {
        if (forward) send(SCI_SETTARGETRANGE, 0, (int)send(SCI_GETLENGTH));
        else send(SCI_SETTARGETRANGE, (int)send(SCI_GETLENGTH), 0);
        pos = (int)send(SCI_SEARCHINTARGET, n.size(), (sptr_t)n.constData());
    }
    if (pos == -1) return false;
    int tstart = (int)send(SCI_GETTARGETSTART);
    int tend = (int)send(SCI_GETTARGETEND);
    send(SCI_SETSEL, tstart, tend);
    send(SCI_SCROLLCARET);
    return true;
}

void Editor::replaceSelection(const QString &text) {
    QByteArray utf8 = text.toUtf8();
    send(SCI_REPLACESEL, 0, (sptr_t)utf8.constData());
}
QString Editor::selectedText() const {
    int len = (int)send(SCI_GETSELTEXT);
    if (len <= 1) return QString();
    std::string buf(len, '\0');
    send(SCI_GETSELTEXT, 0, (sptr_t)buf.data());
    return QString::fromUtf8(buf.c_str());
}
int Editor::countMatches(const QString &needle, bool caseSensitive, bool wholeWord) {
    QByteArray n = needle.toUtf8();
    int flags = 0; if (caseSensitive) flags |= SCFIND_MATCHCASE; if (wholeWord) flags |= SCFIND_WHOLEWORD;
    send(SCI_SETSEARCHFLAGS, flags);
    int count = 0; int start = 0; int end = (int)send(SCI_GETLENGTH);
    while (true) {
        send(SCI_SETTARGETRANGE, start, end);
        int pos = (int)send(SCI_SEARCHINTARGET, n.size(), (sptr_t)n.constData());
        if (pos == -1) break;
        count++;
        start = (int)send(SCI_GETTARGETEND);
        if (start >= end) break;
    }
    return count;
}

void Editor::undo() { send(SCI_UNDO); }
void Editor::redo() { send(SCI_REDO); }
void Editor::cut() { send(SCI_CUT); }
void Editor::copy() { send(SCI_COPY); }
void Editor::paste() { send(SCI_PASTE); }
void Editor::selectAll() { send(SCI_SELECTALL); }

void Editor::setEolMode(EolMode m) { m_eol=m; int mode=SC_EOL_LF; if(m==EolWindows)mode=SC_EOL_CRLF; else if(m==EolMac)mode=SC_EOL_CR; send(SCI_SETEOLMODE,mode); send(SCI_CONVERTEOLS,mode); }
QString Editor::eolName() const { switch(m_eol){case EolWindows:return "Windows (CRLF)"; case EolMac:return "Mac (CR)"; default:return "Unix (LF)";} }

void Editor::zoomInEditor(int delta){ m_zoomLevel+=delta; for(int i=0;i<delta;i++) send(SCI_ZOOMIN); }
void Editor::zoomOutEditor(int delta){ m_zoomLevel-=delta; for(int i=0;i<delta;i++) send(SCI_ZOOMOUT); }
void Editor::zoomReset(){ m_zoomLevel=0; send(SCI_SETZOOM,0); }
void Editor::setShowWhitespace(bool on){ m_showWhitespace=on; send(SCI_SETVIEWWS, on?SCWS_VISIBLEALWAYS:SCWS_INVISIBLE); send(SCI_SETVIEWEOL, on?1:0); }
void Editor::setLineWrap(bool on){ m_wrap=on; send(SCI_SETWRAPMODE, on?SC_WRAP_WORD:SC_WRAP_NONE); }
void Editor::setReadOnlyMode(bool on){ send(SCI_SETREADONLY, on?1:0); }

void Editor::foldAll(){ send(SCI_FOLDALL, SC_FOLDACTION_CONTRACT); }
void Editor::unfoldAll(){ send(SCI_FOLDALL, SC_FOLDACTION_EXPAND); }
void Editor::foldLevel(int level){
    const int target = level + SC_FOLDLEVELBASE;
    for (int line = 0; line < lineCount(); ++line) {
        const int lv = (int)send(SCI_GETFOLDLEVEL, line);
        if ((lv & SC_FOLDLEVELHEADERFLAG) && ((lv & 0xFFFF) == target)) {
            send(SCI_SETFOLDEXPANDED, line, 0);
            send(SCI_FOLDLINE, line, SC_FOLDACTION_CONTRACT);
        }
    }
}

void Editor::duplicateLine(){ send(SCI_SELECTIONDUPLICATE); }
void Editor::deleteLine(){ send(SCI_LINEDELETE); }
void Editor::moveLineUp(){ send(SCI_MOVESELECTEDLINESUP); }
void Editor::moveLineDown(){ send(SCI_MOVESELECTEDLINESDOWN); }

void Editor::toggleComment(const QString &prefix) {
    int start = (int)send(SCI_GETSELECTIONSTART);
    int end = (int)send(SCI_GETSELECTIONEND);
    int firstLine = (int)send(SCI_LINEFROMPOSITION, start);
    int lastLine = (int)send(SCI_LINEFROMPOSITION, end);
    send(SCI_BEGINUNDOACTION);
    QByteArray pfx = (prefix + " ").toUtf8();
    bool all = true;
    for (int l = firstLine; l <= lastLine; ++l) {
        int ls = (int)send(SCI_POSITIONFROMLINE, l);
        int le = (int)send(SCI_GETLINEENDPOSITION, l);
        std::string buf(le-ls+1,'\0'); Sci_TextRangeFull tr{}; tr.chrg.cpMin=ls; tr.chrg.cpMax=le; tr.lpstrText=buf.data();
        send(SCI_GETTEXTRANGEFULL,0,(sptr_t)&tr);
        if (!QString::fromUtf8(buf.c_str()).trimmed().startsWith(prefix)) { all=false; break; }
    }
    for (int l = lastLine; l >= firstLine; --l) {
        int ls = (int)send(SCI_POSITIONFROMLINE, l);
        if (all) {
            int le = (int)send(SCI_GETLINEENDPOSITION, l);
            std::string buf(le-ls+1,'\0'); Sci_TextRangeFull tr{}; tr.chrg.cpMin=ls; tr.chrg.cpMax=le; tr.lpstrText=buf.data();
            send(SCI_GETTEXTRANGEFULL,0,(sptr_t)&tr);
            QString t = QString::fromUtf8(buf.c_str());
            int idx = t.indexOf(prefix);
            if (idx >= 0) { int rem = prefix.size(); if (t.mid(idx+rem,1)==" ") rem++; send(SCI_DELETERANGE, ls+idx, rem); }
        } else {
            send(SCI_INSERTTEXT, ls, (sptr_t)pfx.constData());
        }
    }
    send(SCI_ENDUNDOACTION);
}

void Editor::indentSelection(){ send(SCI_TAB); }
void Editor::unindentSelection(){ send(SCI_BACKTAB); }
void Editor::toUpperCase(){ send(SCI_UPPERCASE); }
void Editor::toLowerCase(){ send(SCI_LOWERCASE); }
static void replaceAllText(Editor *ed, const QString &text) { QByteArray utf8=text.toUtf8(); ed->send(SCI_SETTEXT,0,(sptr_t)utf8.constData()); }
void Editor::trimTrailingSpaces(){ QStringList lines=toPlainText().split('\n'); for(QString &l:lines){ while(l.endsWith(' ')||l.endsWith('\t')) l.chop(1);} replaceAllText(this,lines.join('\n')); }
void Editor::trimLeadingSpaces(){ QStringList lines=toPlainText().split('\n'); for(QString &l:lines){ int i=0; while(i<l.size()&&(l[i]==' '||l[i]=='\t')) i++; l=l.mid(i);} replaceAllText(this,lines.join('\n')); }
void Editor::removeEmptyLines(){ QStringList lines=toPlainText().split('\n'); QStringList out; for(const QString &l:lines) if(!l.trimmed().isEmpty()) out<<l; replaceAllText(this,out.join('\n')); }
void Editor::removeDuplicateLines(){ QStringList lines=toPlainText().split('\n'); QStringList out; QSet<QString> seen; for(const QString &l:lines){ if(seen.contains(l)) continue; seen.insert(l); out<<l;} replaceAllText(this,out.join('\n')); }
void Editor::sortLinesAsc(){ QStringList lines=toPlainText().split('\n'); std::sort(lines.begin(),lines.end(),[](const QString&a,const QString&b){return a.toLower()<b.toLower();}); replaceAllText(this,lines.join('\n')); }
void Editor::sortLinesDesc(){ QStringList lines=toPlainText().split('\n'); std::sort(lines.begin(),lines.end(),[](const QString&a,const QString&b){return a.toLower()>b.toLower();}); replaceAllText(this,lines.join('\n')); }


// ---------------- Macros ----------------
void Editor::startMacro() {
    m_macro.clear();
    m_recording = true;
    send(SCI_STARTRECORD);
}

void Editor::stopMacro() {
    if (!m_recording) return;
    send(SCI_STOPRECORD);
    m_recording = false;
}

void Editor::clearMacro() {
    if (m_recording) return;
    m_macro.clear();
}

void Editor::playMacro() {
    if (m_recording || m_macro.isEmpty()) return;
    send(SCI_BEGINUNDOACTION);
    for (const MacroStep &st : m_macro) {
        if (st.msg == (unsigned int)SCI_REPLACESEL || st.msg == (unsigned int)SCI_INSERTTEXT) {
            send(st.msg, st.wparam, (sptr_t)st.text.constData());
        } else if (st.msg == (unsigned int)SCI_SETTEXT) {
            send(st.msg, 0, (sptr_t)st.text.constData());
        } else {
            send(st.msg, st.wparam, st.lparam);
        }
    }
    send(SCI_ENDUNDOACTION);
}

void Editor::onMacroRecord(unsigned int msg, sptr_t wparam, sptr_t lparam) {
    MacroStep st; st.msg = msg; st.wparam = wparam; st.lparam = 0;
    if (msg == (unsigned int)SCI_REPLACESEL || msg == (unsigned int)SCI_INSERTTEXT) {
        if (lparam) st.text = QByteArray(reinterpret_cast<const char*>(lparam));
        st.lparam = (sptr_t)st.text.constData(); // kept for reference; play uses st.text
    } else if (msg == (unsigned int)SCI_SETTEXT) {
        if (lparam) st.text = QByteArray(reinterpret_cast<const char*>(lparam));
    }
    m_macro.append(st);
    if (m_macro.size() > 100000) { // safety
        m_recording = false;
        send(SCI_STOPRECORD);
    }
}
